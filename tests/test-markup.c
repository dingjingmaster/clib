#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <string.h>

#include <clib/markup.h>
#include <clib/memory.h>

typedef struct
{
    size_t starts;
    size_t ends;
    size_t texts;
    size_t passthrough;
} MarkupState;

typedef struct
{
    CMarkupContext* context;
    size_t          starts;
    size_t          texts;
    size_t          ends;
} MarkupElementState;

static void assert_current_markup_element (const CMarkupContext* context, const char* expected)
{
    CStringView element = {0};

    assert (c_markup_context_get_element (context, &element) == 0);
    if (expected == NULL) {
        assert (element.data == NULL && element.size == 0);
    } else {
        assert (c_string_view_equal (element, c_string_view_from_cstr (expected)));
    }
}

static void assert_current_markup_stack (const CMarkupContext* context, const char* const* expected, size_t count)
{
    CStringView elements[4];
    size_t      actual = 99;

    assert (count <= sizeof (elements) / sizeof (elements[0]));
    assert (c_markup_context_get_element_stack (context, elements, sizeof (elements) / sizeof (elements[0]), &actual) ==
            0);
    assert (actual == count);
    for (size_t index = 0; index != count; ++index)
        assert (c_string_view_equal (elements[index], c_string_view_from_cstr (expected[index])));

    actual = 99;
    assert (c_markup_context_get_element_stack (context, NULL, 0, &actual) == 0);
    assert (actual == count);
}

static void on_start (CStringView element, const CStringView* names, const CStringView* values, size_t count,
                      void* userData)
{
    MarkupState* state = userData;
    ++state->starts;
    if (state->starts == 1) {
        assert (c_string_view_equal (element, c_string_view_from_cstr ("root")) && count == 1);
        assert (c_string_view_equal (names[0], c_string_view_from_cstr ("id")) &&
                c_string_view_equal (values[0], c_string_view_from_cstr ("7")));
    }
}

static void on_end (CStringView element, void* userData)
{
    MarkupState* state = userData;
    assert (element.size != 0);
    ++state->ends;
}

static void on_text (CStringView text, void* userData)
{
    MarkupState* state = userData;
    if (text.size != 0) {
        ++state->texts;
    }
}

static void on_passthrough (CStringView text, void* userData)
{
    MarkupState* state = userData;
    assert (text.size >= 4);
    ++state->passthrough;
}

static char* markup_vprintf_helper (const char* format, ...)
{
    char*   result;
    va_list args;

    va_start (args, format);
    result = c_markup_vprintf_escaped (format, args);
    va_end (args);
    return result;
}

static void on_element_start (CStringView element, const CStringView* names, const CStringView* values, size_t count,
                              void* userData)
{
    MarkupElementState* state = userData;
    const char* const   rootStack[] = {"root"};
    const char* const   childStack[] = {"child", "root"};

    (void)names;
    (void)values;
    (void)count;
    assert_current_markup_element (state->context, state->starts == 0 ? "root" : "child");
    assert_current_markup_stack (state->context, state->starts == 0 ? rootStack : childStack,
                                 state->starts == 0 ? 1 : 2);
    assert (c_string_view_equal (element, state->starts == 0 ? c_string_view_from_cstr ("root")
                                                             : c_string_view_from_cstr ("child")));
    ++state->starts;
}

static void on_element_text (CStringView text, void* userData)
{
    MarkupElementState* state = userData;
    const char* const   childStack[] = {"child", "root"};
    CStringView         elements[1];
    size_t              count = 0;

    if (text.size == 0)
        return;
    assert_current_markup_element (state->context, "child");
    assert_current_markup_stack (state->context, childStack, 2);
    errno = 0;
    assert (c_markup_context_get_element_stack (state->context, elements, 1, &count) == -1 && errno == ERANGE &&
            count == 2);
    ++state->texts;
}

static void on_element_end (CStringView element, void* userData)
{
    MarkupElementState* state = userData;
    const char* const   rootStack[] = {"root"};
    const char* const   childStack[] = {"child", "root"};

    assert_current_markup_element (state->context, state->ends == 0 ? "child" : "root");
    assert_current_markup_stack (state->context, state->ends == 0 ? childStack : rootStack, state->ends == 0 ? 2 : 1);
    assert (c_string_view_equal (element, state->ends == 0 ? c_string_view_from_cstr ("child")
                                                           : c_string_view_from_cstr ("root")));
    ++state->ends;
}

static void test_markup_parse (void)
{
    static const CMarkupParser parser = {on_start, on_end, on_text, on_passthrough};
    MarkupState                state = {0};
    size_t                     errorOffset = 0;
    char                       buffer[32];
    size_t                     required;

    assert (c_markup_parse (c_string_view_from_cstr ("<root id=\"7\"><child/>hello<!--x--><![CDATA[y]]></root>"),
                            &parser, &state, &errorOffset) == 0);
    assert (errorOffset == strlen ("<root id=\"7\"><child/>hello<!--x--><![CDATA[y]]></root>") && state.starts == 2 &&
            state.ends == 2 && state.texts == 1 && state.passthrough == 2);
    assert (c_markup_escape_text (c_string_view_from_cstr ("<&\"'"), buffer, sizeof (buffer), &required) == 0 &&
            required == 21 && memcmp (buffer, "&lt;&amp;&quot;&apos;", required) == 0);
    assert (c_markup_unescape_text (c_string_view_from_cstr ("&lt;&#38;&#x1F600;"), buffer, sizeof (buffer),
                                    &required) == 0 &&
            required == 6 && memcmp (buffer, "<\x26\xF0\x9F\x98\x80", required) == 0);
    errno = 0;
    assert (c_markup_unescape_text (c_string_view_from_cstr ("&#xD800;"), buffer, sizeof (buffer), &required) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_markup_unescape_text (c_string_view_from_cstr ("&#0;"), buffer, sizeof (buffer), &required) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_markup_unescape_text (c_string_view_from_cstr ("&unknown;"), buffer, sizeof (buffer), &required) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_markup_unescape_text (c_string_view_from_cstr ("&amp;"), buffer, 0, &required) == -1 && errno == ERANGE &&
            required == 1);
}

static void test_markup_printf_escaped (void)
{
    char* output;

    output = c_markup_printf_escaped ("<item name=\"%s\" count=\"%d\">%s</item>", "Tea & <Coffee>", 5, "A\"B'");
    assert (output != NULL);
    assert (strcmp (output, "<item name=\"Tea &amp; &lt;Coffee&gt;\" count=\"5\">A&quot;B&apos;</item>") == 0);
    c_free (output);

    output = markup_vprintf_helper ("<root>%s</root>", "<literal>");
    assert (output != NULL);
    assert (strcmp (output, "<root>&lt;literal&gt;</root>") == 0);
    c_free (output);

    errno = 0;
    assert (c_markup_printf_escaped (NULL) == NULL && errno == EINVAL);
}

static void test_markup_errors (void)
{
    static const CMarkupParser parser = {0};
    size_t                     errorOffset;

    errno = 0;
    assert (c_markup_parse (c_string_view_from_cstr ("<a><b></a>"), &parser, NULL, &errorOffset) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_markup_parse (c_string_view_from_cstr ("<a>"), &parser, NULL, &errorOffset) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_markup_parse (c_string_view_from_cstr ("<a x=\"1\" x=\"2\"/>"), &parser, NULL, &errorOffset) == -1 &&
            errno == EINVAL);
}

static void test_markup_context (void)
{
    static const CMarkupParser parser = {on_start, on_end, on_text, on_passthrough};
    CMarkupContext*            context;
    MarkupState                state = {0};
    size_t                     errorOffset;
    size_t                     offset;
    size_t                     line;
    size_t                     column;

    context = c_markup_context_new (&parser, &state);
    assert (context != NULL);
    assert (c_markup_context_get_user_data (context) == &state);
    assert (c_markup_context_get_position (context, &offset, &line, &column) == 0);
    assert (offset == 0 && line == 1 && column == 1);
    assert (c_markup_context_get_offset (context, &offset) == 0 && offset == 0);
    assert (c_markup_context_parse (context, c_string_view_from_cstr ("<root id=\"7\">")) == 0);
    assert (c_markup_context_get_position (context, &offset, &line, &column) == 0);
    assert (offset == strlen ("<root id=\"7\">") && line == 1 && column == strlen ("<root id=\"7\">") + 1);
    assert (c_markup_context_get_offset (context, &offset) == 0 && offset == strlen ("<root id=\"7\">"));
    assert (state.starts == 1 && state.ends == 0);
    assert (c_markup_context_parse (context, c_string_view_from_cstr ("ok\n</root>")) == 0);
    assert (c_markup_context_get_position (context, &offset, &line, &column) == 0);
    assert (offset == strlen ("<root id=\"7\">ok\n</root>") && line == 2 && column == strlen ("</root>") + 1);
    assert (c_markup_context_end_parse (context, &errorOffset) == 0 &&
            errorOffset == strlen ("<root id=\"7\">ok\n</root>"));
    assert (state.starts == 1 && state.ends == 1 && state.texts == 1);
    errno = 0;
    assert (c_markup_context_parse (context, c_string_view_from_cstr ("x")) == -1 && errno == EINVAL);
    c_markup_context_free (context);
    context = c_markup_context_new (&parser, &state);
    assert (context != NULL);
    assert (c_markup_context_parse (context, c_string_view_from_cstr ("<root/>")) == 0);
    assert (c_markup_context_end_parse (context, NULL) == 0);
    c_markup_context_free (context);
    context = c_markup_context_new (&parser, &state);
    assert (context != NULL);
    assert (c_markup_context_get_user_data (context) == &state);
    errno = 0;
    assert (c_markup_context_parse (context, c_string_view_from_cstr ("<a x=\"1\" x=\"2\"/>")) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_markup_context_end_parse (context, NULL) == -1 && errno == EINVAL);
    assert (c_markup_context_get_position (context, &offset, &line, &column) == 0);
    assert (offset == strlen ("<a x=\"1\" ") && line == 1 && column == strlen ("<a x=\"1\" ") + 1);
    assert (c_markup_context_get_offset (context, &offset) == 0 && offset == strlen ("<a x=\"1\" "));
    errno = 0;
    assert (c_markup_context_get_offset (context, NULL) == -1 && errno == EINVAL);
    c_markup_context_free (context);
    errno = 0;
    assert (c_markup_context_get_position (NULL, &offset, &line, &column) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_markup_context_get_offset (NULL, &offset) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_markup_context_get_user_data (NULL) == NULL && errno == EINVAL);
}

static void test_markup_context_get_element (void)
{
    static const CMarkupParser parser = {on_element_start, on_element_end, on_element_text, NULL};
    MarkupElementState         state = {0};
    CMarkupContext*            context;
    size_t                     errorOffset;

    context = c_markup_context_new (&parser, &state);
    assert (context != NULL);
    state.context = context;
    assert_current_markup_element (context, NULL);
    assert_current_markup_stack (context, NULL, 0);
    assert (c_markup_context_parse (context, c_string_view_from_cstr ("<root><child>text</child></root>")) == 0);
    assert_current_markup_element (context, NULL);
    assert_current_markup_stack (context, NULL, 0);
    assert (c_markup_context_end_parse (context, &errorOffset) == 0);
    assert_current_markup_element (context, NULL);
    assert_current_markup_stack (context, NULL, 0);
    assert (state.starts == 2 && state.texts == 1 && state.ends == 2);
    c_markup_context_free (context);

    errno = 0;
    assert (c_markup_context_get_element (NULL, &(CStringView){0}) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_markup_context_get_element_stack (NULL, NULL, 0, &(size_t){0}) == -1 && errno == EINVAL);
}

static void test_markup_collect_attributes (void)
{
    CStringView names[] = {
        c_string_view_from_cstr ("id"),
        c_string_view_from_cstr ("enabled"),
        c_string_view_from_cstr ("mode"),
    };
    CStringView values[] = {
        c_string_view_from_cstr ("7"),
        c_string_view_from_cstr ("yes"),
        c_string_view_from_cstr ("debug"),
    };
    CStringView id = {0};
    char*       mode = NULL;
    bool        enabled = false;
    int         tristate = 99;

    assert (c_markup_collect_attributes (
                c_string_view_from_cstr ("root"), names, values, 3, C_MARKUP_COLLECT_STRING,
                c_string_view_from_cstr ("id"), &id, C_MARKUP_COLLECT_BOOLEAN, c_string_view_from_cstr ("enabled"),
                &enabled, C_MARKUP_COLLECT_STRDUP, c_string_view_from_cstr ("mode"), &mode, C_MARKUP_COLLECT_TRISTATE,
                c_string_view_from_cstr ("missing"), &tristate, C_MARKUP_COLLECT_INVALID) == 0);
    assert (c_string_view_equal (id, c_string_view_from_cstr ("7")));
    assert (enabled);
    assert (mode != NULL && strcmp (mode, "debug") == 0);
    assert (tristate == -1);
    c_free (mode);

    errno = 0;
    assert (c_markup_collect_attributes (c_string_view_from_cstr ("root"), names, values, 3, C_MARKUP_COLLECT_STRING,
                                         c_string_view_from_cstr ("id"), &id, C_MARKUP_COLLECT_INVALID) == -1 &&
            errno == EINVAL);

    errno = 0;
    assert (c_markup_collect_attributes (c_string_view_from_cstr ("root"), names, values, 1, C_MARKUP_COLLECT_STRING,
                                         c_string_view_from_cstr ("missing"), &id, C_MARKUP_COLLECT_INVALID) == -1 &&
            errno == EINVAL);

    {
        CStringView badName[] = {c_string_view_from_cstr ("enabled")};
        CStringView badValue[] = {c_string_view_from_cstr ("maybe")};

        errno = 0;
        assert (c_markup_collect_attributes (c_string_view_from_cstr ("root"), badName, badValue, 1,
                                             C_MARKUP_COLLECT_BOOLEAN, c_string_view_from_cstr ("enabled"), &enabled,
                                             C_MARKUP_COLLECT_INVALID) == -1 &&
                errno == EINVAL);
    }
}

int main (void)
{
    test_markup_parse ();
    test_markup_printf_escaped ();
    test_markup_errors ();
    test_markup_context ();
    test_markup_context_get_element ();
    test_markup_collect_attributes ();
    return 0;
}
