#include "markup.h"

#include <clib/format.h>
#include <clib/memory.h>
#include <clib/string-util.h>
#include <clib/utf8.h>

#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

static bool c_markup_name_first (unsigned char value)
{
    return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') || value == '_' || value == ':';
}

static bool c_markup_name_nth (unsigned char value)
{
    return c_markup_name_first (value) || (value >= '0' && value <= '9') || value == '-' || value == '.';
}

static bool c_markup_has_attribute (const CStringView* names, size_t count, CStringView name)
{
    size_t index;

    for (index = 0; index < count; ++index)
        if (names[index].size == name.size && memcmp (names[index].data, name.data, name.size) == 0)
            return true;
    return false;
}

static void c_markup_skip_space (CStringView input, size_t* offset)
{
    while (*offset < input.size && (input.data[*offset] == ' ' || input.data[*offset] == '\t' ||
                                    input.data[*offset] == '\r' || input.data[*offset] == '\n')) {
        ++*offset;
    }
}

static int c_markup_fail (size_t* errorOffset, size_t offset, int error)
{
    if (errorOffset != NULL) {
        *errorOffset = offset;
    }
    errno = error == C_MARKUP_ERROR_INVALID_UTF8 ? EILSEQ : EINVAL;
    return -1;
}

static bool c_markup_equal (CStringView left, CStringView right)
{
    return left.size == right.size && memcmp (left.data, right.data, left.size) == 0;
}

static const char* c_markup_find_conversion (const char* format, const char** after)
{
    const char* start = format;
    const char* current;

    while (*start != '\0' && *start != '%')
        ++start;
    if (*start == '\0') {
        *after = start;
        return NULL;
    }
    current = start + 1;
    if (*current == '\0') {
        *after = current;
        return NULL;
    }
    if (*current >= '0' && *current <= '9') {
        const char* next = current;

        while (*next >= '0' && *next <= '9')
            ++next;
        if (*next == '$')
            current = next + 1;
    }
    while (*current == '\'' || *current == '-' || *current == '+' || *current == ' ' || *current == '#' ||
           *current == '0')
        ++current;
    if (*current == '*') {
        ++current;
        if (*current >= '0' && *current <= '9') {
            const char* next = current;

            while (*next >= '0' && *next <= '9')
                ++next;
            if (*next == '$')
                current = next + 1;
        }
    } else {
        while (*current >= '0' && *current <= '9')
            ++current;
    }
    if (*current == '.') {
        ++current;
        if (*current == '*') {
            ++current;
            if (*current >= '0' && *current <= '9') {
                const char* next = current;

                while (*next >= '0' && *next <= '9')
                    ++next;
                if (*next == '$')
                    current = next + 1;
            }
        } else {
            while (*current >= '0' && *current <= '9')
                ++current;
        }
    }
    while (*current == 'h' || *current == 'L' || *current == 'l' || *current == 'j' || *current == 'z' ||
           *current == 'Z' || *current == 't')
        ++current;
    if (*current != '\0')
        ++current;
    *after = current;
    return start;
}

static int c_markup_append_escaped_text (CString* string, const char* text, size_t size)
{
    char*  escaped;
    size_t required = 0;
    int    status;

    status = c_markup_escape_text ((CStringView){text, size}, NULL, 0, &required);
    if (status != 0 && errno != ERANGE)
        return -1;
    escaped = c_malloc (required + 1);
    if (escaped == NULL)
        return -1;
    if (c_markup_escape_text ((CStringView){text, size}, escaped, required + 1, &required) != 0) {
        c_free (escaped);
        return -1;
    }
    status = c_string_append_length (string, escaped, required);
    c_free (escaped);
    return status;
}

typedef struct
{
    CMarkupCollectType type;
    CStringView        name;
    void*              output;
    CStringView        value;
    bool               found;
    bool               booleanValue;
    int                tristateValue;
    char*              stringValue;
} CMarkupCollectSpec;

static int c_markup_collect_parse_boolean (CStringView value, bool* result)
{
    if ((value.size == 4 && c_ascii_strncasecmp (value.data, "true", 4) == 0) ||
        (value.size == 1 && c_ascii_strncasecmp (value.data, "t", 1) == 0) ||
        (value.size == 3 && c_ascii_strncasecmp (value.data, "yes", 3) == 0) ||
        (value.size == 1 && c_ascii_strncasecmp (value.data, "y", 1) == 0) ||
        (value.size == 1 && value.data[0] == '1')) {
        *result = true;
        return 0;
    }
    if ((value.size == 5 && c_ascii_strncasecmp (value.data, "false", 5) == 0) ||
        (value.size == 1 && c_ascii_strncasecmp (value.data, "f", 1) == 0) ||
        (value.size == 2 && c_ascii_strncasecmp (value.data, "no", 2) == 0) ||
        (value.size == 1 && c_ascii_strncasecmp (value.data, "n", 1) == 0) ||
        (value.size == 1 && value.data[0] == '0')) {
        *result = false;
        return 0;
    }
    errno = EINVAL;
    return -1;
}

int c_markup_collect_attributes (CStringView element, const CStringView* names, const CStringView* values, size_t count,
                                 CMarkupCollectType firstType, ...)
{
    CMarkupCollectSpec specs[40];
    size_t             specCount = 0;
    CMarkupCollectType type = firstType;
    va_list            args;

    (void)element;
    if (count != 0 && (names == NULL || values == NULL)) {
        errno = EINVAL;
        return -1;
    }
    va_start (args, firstType);
    while (type != C_MARKUP_COLLECT_INVALID) {
        CStringView name = va_arg (args, CStringView);
        void*       output = va_arg (args, void*);

        if (specCount == sizeof (specs) / sizeof (specs[0]) || name.data == NULL || name.size == 0) {
            va_end (args);
            errno = EINVAL;
            return -1;
        }
        for (size_t index = 0; index != specCount; ++index) {
            if (c_markup_equal (specs[index].name, name)) {
                va_end (args);
                errno = EINVAL;
                return -1;
            }
        }
        specs[specCount] = (CMarkupCollectSpec){
            type, name, output, {0}, false, false, -1, NULL,
        };
        specCount++;
        type = va_arg (args, CMarkupCollectType);
    }
    va_end (args);
    for (size_t attr = 0; attr != count; ++attr) {
        bool found = false;

        for (size_t spec = 0; spec != specCount; ++spec) {
            if (!c_markup_equal (specs[spec].name, names[attr]))
                continue;
            if (specs[spec].found) {
                errno = EINVAL;
                return -1;
            }
            specs[spec].found = true;
            specs[spec].value = values[attr];
            found = true;
            break;
        }
        if (!found) {
            errno = EINVAL;
            return -1;
        }
    }
    for (size_t spec = 0; spec != specCount; ++spec) {
        CMarkupCollectType baseType = specs[spec].type & (C_MARKUP_COLLECT_OPTIONAL - 1);
        bool optional = (specs[spec].type & C_MARKUP_COLLECT_OPTIONAL) != 0 || baseType == C_MARKUP_COLLECT_TRISTATE;

        if (!specs[spec].found && !optional) {
            errno = EINVAL;
            return -1;
        }
        if (!specs[spec].found)
            continue;
        if (baseType == C_MARKUP_COLLECT_BOOLEAN || baseType == C_MARKUP_COLLECT_TRISTATE) {
            bool parsed;

            if (c_markup_collect_parse_boolean (specs[spec].value, &parsed) != 0)
                goto error;
            specs[spec].booleanValue = parsed;
            specs[spec].tristateValue = parsed ? 1 : 0;
        } else if (baseType == C_MARKUP_COLLECT_STRDUP) {
            specs[spec].stringValue = c_string_view_to_cstr (specs[spec].value);
            if (specs[spec].stringValue == NULL)
                goto error;
        } else if (baseType != C_MARKUP_COLLECT_STRING) {
            errno = EINVAL;
            goto error;
        }
    }
    for (size_t spec = 0; spec != specCount; ++spec) {
        CMarkupCollectType baseType = specs[spec].type & (C_MARKUP_COLLECT_OPTIONAL - 1);

        if (specs[spec].output == NULL) {
            c_free (specs[spec].stringValue);
            continue;
        }
        if (baseType == C_MARKUP_COLLECT_STRING)
            *(CStringView*)specs[spec].output = specs[spec].found ? specs[spec].value : (CStringView){0};
        else if (baseType == C_MARKUP_COLLECT_STRDUP)
            *(char**)specs[spec].output = specs[spec].stringValue;
        else if (baseType == C_MARKUP_COLLECT_BOOLEAN)
            *(bool*)specs[spec].output = specs[spec].found ? specs[spec].booleanValue : false;
        else if (baseType == C_MARKUP_COLLECT_TRISTATE)
            *(int*)specs[spec].output = specs[spec].found ? specs[spec].tristateValue : -1;
    }
    return 0;

error:
    for (size_t spec = 0; spec != specCount; ++spec)
        c_free (specs[spec].stringValue);
    return -1;
}

struct _CMarkupContext
{
    CMarkupParser parser;
    void*         userData;
    char*         data;
    size_t        size;
    size_t        capacity;
    size_t        parseOffset;
    size_t        stackSize;
    size_t        stackCapacity;
    struct
    {
        size_t start;
        size_t size;
    }*     stack;
    bool   seenRoot;
    int    error;
    size_t errorOffset;
    bool   ended;
};

static int c_markup_context_push_element (CMarkupContext* context, size_t nameStart, size_t nameSize)
{
    if (context->stackSize == context->stackCapacity) {
        size_t nextCapacity = context->stackCapacity == 0 ? 8 : context->stackCapacity * 2;
        void*  nextStack = c_realloc (context->stack, nextCapacity * sizeof (*context->stack));
        if (nextStack == NULL)
            return -1;
        context->stack = nextStack;
        context->stackCapacity = nextCapacity;
    }
    context->stack[context->stackSize].start = nameStart;
    context->stack[context->stackSize].size = nameSize;
    ++context->stackSize;
    return 0;
}

int c_markup_parse (CStringView input, const CMarkupParser* parser, void* userData, size_t* errorOffset)
{
    CStringView* stack = NULL;
    CStringView* names = NULL;
    CStringView* values = NULL;
    size_t       stackSize = 0;
    size_t       stackCapacity = 0;
    size_t       attributeCount;
    size_t       attributeCapacity;
    size_t       offset = 0;
    size_t       textStart = 0;
    size_t       start;
    size_t       nameEnd;
    size_t       elementStart;
    CStringView  elementName;
    size_t       end;
    size_t       nextCapacity;
    char         quote;
    bool         seenRoot = false;
    int          result = -1;

    if ((input.data == NULL && input.size != 0) || parser == NULL || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (input, errorOffset) != 0) {
        errno = EILSEQ;
        return -1;
    }
    while (offset < input.size) {
        if (input.data[offset] != '<') {
            ++offset;
            continue;
        }
        if (offset > textStart && parser->text != NULL) {
            parser->text ((CStringView){input.data + textStart, offset - textStart}, userData);
        }
        start = offset;
        if (offset + 4 <= input.size && memcmp (input.data + offset, "<!--", 4) == 0) {
            end = offset + 4;
            while (end + 2 < input.size && memcmp (input.data + end, "-->", 3) != 0) {
                ++end;
            }
            if (end + 2 >= input.size) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            end += 3;
            if (parser->passthrough != NULL) {
                parser->passthrough ((CStringView){input.data + start, end - start}, userData);
            }
            offset = end;
            textStart = offset;
            continue;
        }
        if (offset + 9 <= input.size && memcmp (input.data + offset, "<![CDATA[", 9) == 0) {
            end = offset + 9;
            while (end + 2 < input.size && memcmp (input.data + end, "]]>", 3) != 0) {
                ++end;
            }
            if (end + 2 >= input.size) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            end += 3;
            if (parser->passthrough != NULL) {
                parser->passthrough ((CStringView){input.data + start, end - start}, userData);
            }
            offset = end;
            textStart = offset;
            continue;
        }
        if (offset + 2 < input.size && input.data[offset + 1] == '?') {
            end = offset + 2;
            while (end + 1 < input.size && !(input.data[end] == '?' && input.data[end + 1] == '>')) {
                ++end;
            }
            if (end + 1 >= input.size) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            end += 2;
            if (parser->passthrough != NULL) {
                parser->passthrough ((CStringView){input.data + start, end - start}, userData);
            }
            offset = end;
            textStart = offset;
            continue;
        }
        ++offset;
        if (offset < input.size && input.data[offset] == '/') {
            ++offset;
            start = offset;
            if (offset >= input.size || !c_markup_name_first ((unsigned char)input.data[offset])) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            while (offset < input.size && c_markup_name_nth ((unsigned char)input.data[offset])) {
                ++offset;
            }
            if (stackSize == 0 ||
                !c_markup_equal (stack[stackSize - 1], (CStringView){input.data + start, offset - start})) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_MISMATCHED_ELEMENT);
                goto done;
            }
            c_markup_skip_space (input, &offset);
            if (offset >= input.size || input.data[offset] != '>') {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            if (parser->endElement != NULL) {
                parser->endElement (stack[stackSize - 1], userData);
            }
            --stackSize;
            ++offset;
            textStart = offset;
            continue;
        }
        elementStart = offset;
        if (offset >= input.size || !c_markup_name_first ((unsigned char)input.data[offset])) {
            result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
            goto done;
        }
        while (offset < input.size && c_markup_name_nth ((unsigned char)input.data[offset])) {
            ++offset;
        }
        elementName = (CStringView){input.data + elementStart, offset - elementStart};
        if (stackSize == 0) {
            if (seenRoot) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            seenRoot = true;
        }
        attributeCount = 0;
        attributeCapacity = 0;
        for (;;) {
            c_markup_skip_space (input, &offset);
            if (offset >= input.size) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            if (input.data[offset] == '>') {
                ++offset;
                break;
            }
            if (input.data[offset] == '/' && offset + 1 < input.size && input.data[offset + 1] == '>') {
                offset += 2;
                break;
            }
            start = offset;
            if (!c_markup_name_first ((unsigned char)input.data[offset])) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            while (offset < input.size && c_markup_name_nth ((unsigned char)input.data[offset])) {
                ++offset;
            }
            nameEnd = offset;
            c_markup_skip_space (input, &offset);
            if (offset >= input.size || input.data[offset] != '=') {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            ++offset;
            c_markup_skip_space (input, &offset);
            if (offset >= input.size || (input.data[offset] != '\'' && input.data[offset] != '"')) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            quote = input.data[offset++];
            end = offset;
            while (end < input.size && input.data[end] != quote) {
                if (input.data[end] == '<') {
                    result = c_markup_fail (errorOffset, end, C_MARKUP_ERROR_PARSE);
                    goto done;
                }
                ++end;
            }
            if (end >= input.size) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            if (c_markup_has_attribute (names, attributeCount, (CStringView){input.data + start, nameEnd - start})) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            if (attributeCount == attributeCapacity) {
                nextCapacity = attributeCapacity == 0 ? 4 : attributeCapacity * 2;
                names = c_realloc (names, nextCapacity * sizeof (*names));
                values = c_realloc (values, nextCapacity * sizeof (*values));
                if (names == NULL || values == NULL) {
                    result = -1;
                    goto done;
                }
                attributeCapacity = nextCapacity;
            }
            names[attributeCount] = (CStringView){input.data + start, nameEnd - start};
            values[attributeCount++] = (CStringView){input.data + offset, end - offset};
            offset = end + 1;
        }
        if (stackSize == stackCapacity) {
            nextCapacity = stackCapacity == 0 ? 8 : stackCapacity * 2;
            stack = c_realloc (stack, nextCapacity * sizeof (*stack));
            if (stack == NULL) {
                result = -1;
                goto done;
            }
            stackCapacity = nextCapacity;
        }
        stack[stackSize++] = elementName;
        if (parser->startElement != NULL) {
            parser->startElement (stack[stackSize - 1], names, values, attributeCount, userData);
        }
        if (input.data[offset - 2] == '/' && input.data[offset - 1] == '>') {
            if (parser->endElement != NULL) {
                parser->endElement (stack[stackSize - 1], userData);
            }
            --stackSize;
        }
        textStart = offset;
    }
    if (textStart < input.size && parser->text != NULL) {
        parser->text ((CStringView){input.data + textStart, input.size - textStart}, userData);
    }
    if (!seenRoot || stackSize != 0) {
        result = c_markup_fail (errorOffset, input.size, C_MARKUP_ERROR_UNEXPECTED_EOF);
        goto done;
    }
    *errorOffset = input.size;
    result = 0;
done:
    c_free (stack);
    c_free (names);
    c_free (values);
    return result;
}

CMarkupContext* c_markup_context_new (const CMarkupParser* parser, void* userData)
{
    CMarkupContext* context;

    if (parser == NULL) {
        errno = EINVAL;
        return NULL;
    }
    context = c_malloc0 (sizeof (*context));
    if (context == NULL) {
        return NULL;
    }
    context->parser = *parser;
    context->userData = userData;
    return context;
}

static int c_markup_context_fail (CMarkupContext* context, size_t offset, int error)
{
    context->error = error;
    context->errorOffset = offset;
    errno = error == C_MARKUP_ERROR_INVALID_UTF8 ? EILSEQ : EINVAL;
    return -1;
}

static bool c_markup_context_name_first (char value)
{
    return c_markup_name_first ((unsigned char)value);
}

static bool c_markup_context_name_nth (char value)
{
    return c_markup_name_nth ((unsigned char)value);
}

static int c_markup_context_consume (CMarkupContext* context)
{
    size_t offset = context->parseOffset;

    while (offset < context->size) {
        size_t start;
        size_t end;

        if (context->data[offset] != '<') {
            start = offset;
            while (offset < context->size && context->data[offset] != '<')
                ++offset;
            if (context->parser.text != NULL && offset != start)
                context->parser.text ((CStringView){context->data + start, offset - start}, context->userData);
            continue;
        }
        start = offset;
        if (offset + 4 <= context->size && memcmp (context->data + offset, "<!--", 4) == 0) {
            end = offset + 4;
            while (end + 2 < context->size && memcmp (context->data + end, "-->", 3) != 0)
                ++end;
            if (end + 2 >= context->size) {
                offset = start;
                break;
            }
            end += 3;
            if (context->parser.passthrough != NULL)
                context->parser.passthrough ((CStringView){context->data + start, end - start}, context->userData);
            offset = end;
            continue;
        }
        if (offset + 9 <= context->size && memcmp (context->data + offset, "<![CDATA[", 9) == 0) {
            end = offset + 9;
            while (end + 2 < context->size && memcmp (context->data + end, "]]>", 3) != 0)
                ++end;
            if (end + 2 >= context->size) {
                offset = start;
                break;
            }
            end += 3;
            if (context->parser.passthrough != NULL)
                context->parser.passthrough ((CStringView){context->data + start, end - start}, context->userData);
            offset = end;
            continue;
        }
        if (offset + 2 <= context->size && context->data[offset + 1] == '?') {
            end = offset + 2;
            while (end + 1 < context->size && !(context->data[end] == '?' && context->data[end + 1] == '>'))
                ++end;
            if (end + 1 >= context->size) {
                offset = start;
                break;
            }
            end += 2;
            if (context->parser.passthrough != NULL)
                context->parser.passthrough ((CStringView){context->data + start, end - start}, context->userData);
            offset = end;
            continue;
        }
        ++offset;
        if (offset < context->size && context->data[offset] == '/') {
            size_t nameStart;
            ++offset;
            nameStart = offset;
            if (offset >= context->size) {
                offset = start;
                break;
            }
            if (!c_markup_context_name_first (context->data[offset]))
                return c_markup_context_fail (context, offset, C_MARKUP_ERROR_PARSE);
            while (offset < context->size && c_markup_context_name_nth (context->data[offset]))
                ++offset;
            end = offset;
            c_markup_skip_space ((CStringView){context->data, context->size}, &offset);
            if (offset >= context->size) {
                offset = start;
                break;
            }
            if (context->data[offset] != '>')
                return c_markup_context_fail (context, offset, C_MARKUP_ERROR_PARSE);
            if (context->stackSize == 0 || context->stack[context->stackSize - 1].size != end - nameStart ||
                memcmp (context->data + context->stack[context->stackSize - 1].start, context->data + nameStart,
                        end - nameStart) != 0)
                return c_markup_context_fail (context, nameStart, C_MARKUP_ERROR_MISMATCHED_ELEMENT);
            if (context->parser.endElement != NULL)
                context->parser.endElement ((CStringView){context->data + nameStart, end - nameStart},
                                            context->userData);
            --context->stackSize;
            offset += 1;
            continue;
        }
        {
            size_t       nameStart = offset;
            size_t       nameEnd;
            size_t       attributeCount = 0;
            size_t       attributeCapacity = 0;
            CStringView* names = NULL;
            CStringView* values = NULL;
            bool         selfClosing = false;
            bool         complete = false;
            char         quote = 0;

            if (offset >= context->size) {
                offset = start;
                break;
            }
            if (!c_markup_context_name_first (context->data[offset])) {
                c_free (names);
                c_free (values);
                return c_markup_context_fail (context, offset, C_MARKUP_ERROR_PARSE);
            }
            while (offset < context->size && c_markup_context_name_nth (context->data[offset]))
                ++offset;
            nameEnd = offset;
            for (;;) {
                size_t attributeStart;
                size_t attributeNameEnd;
                size_t valueStart;

                c_markup_skip_space ((CStringView){context->data, context->size}, &offset);
                if (offset >= context->size)
                    break;
                if (context->data[offset] == '>') {
                    ++offset;
                    complete = true;
                    break;
                }
                if (context->data[offset] == '/' && offset + 1 < context->size && context->data[offset + 1] == '>') {
                    selfClosing = true;
                    offset += 2;
                    complete = true;
                    break;
                }
                attributeStart = offset;
                if (!c_markup_context_name_first (context->data[offset])) {
                    c_free (names);
                    c_free (values);
                    return c_markup_context_fail (context, offset, C_MARKUP_ERROR_PARSE);
                }
                while (offset < context->size && c_markup_context_name_nth (context->data[offset]))
                    ++offset;
                attributeNameEnd = offset;
                c_markup_skip_space ((CStringView){context->data, context->size}, &offset);
                if (offset >= context->size)
                    break;
                if (context->data[offset] != '=') {
                    c_free (names);
                    c_free (values);
                    return c_markup_context_fail (context, offset, C_MARKUP_ERROR_PARSE);
                }
                ++offset;
                c_markup_skip_space ((CStringView){context->data, context->size}, &offset);
                if (offset >= context->size)
                    break;
                if (context->data[offset] != '\'' && context->data[offset] != '"') {
                    c_free (names);
                    c_free (values);
                    return c_markup_context_fail (context, offset, C_MARKUP_ERROR_PARSE);
                }
                quote = context->data[offset++];
                valueStart = offset;
                while (offset < context->size && context->data[offset] != quote) {
                    if (context->data[offset] == '<') {
                        c_free (names);
                        c_free (values);
                        return c_markup_context_fail (context, offset, C_MARKUP_ERROR_PARSE);
                    }
                    ++offset;
                }
                if (offset >= context->size)
                    break;
                if (c_markup_has_attribute (
                        names, attributeCount,
                        (CStringView){context->data + attributeStart, attributeNameEnd - attributeStart})) {
                    c_free (names);
                    c_free (values);
                    return c_markup_context_fail (context, attributeStart, C_MARKUP_ERROR_PARSE);
                }
                if (attributeCount == attributeCapacity) {
                    size_t       nextCapacity = attributeCapacity == 0 ? 4 : attributeCapacity * 2;
                    CStringView* nextNames = c_malloc (nextCapacity * sizeof (*names));
                    CStringView* nextValues = c_malloc (nextCapacity * sizeof (*values));
                    if (nextNames == NULL || nextValues == NULL) {
                        c_free (nextNames);
                        c_free (nextValues);
                        c_free (names);
                        c_free (values);
                        return -1;
                    }
                    if (attributeCount != 0) {
                        memcpy (nextNames, names, attributeCount * sizeof (*names));
                        memcpy (nextValues, values, attributeCount * sizeof (*values));
                    }
                    c_free (names);
                    c_free (values);
                    names = nextNames;
                    values = nextValues;
                    attributeCapacity = nextCapacity;
                }
                names[attributeCount] =
                    (CStringView){context->data + attributeStart, attributeNameEnd - attributeStart};
                values[attributeCount++] = (CStringView){context->data + valueStart, offset - valueStart};
                ++offset;
            }
            if (!complete) {
                c_free (names);
                c_free (values);
                offset = start;
                break;
            }
            if (context->stackSize == 0 && context->seenRoot) {
                c_free (names);
                c_free (values);
                return c_markup_context_fail (context, start, C_MARKUP_ERROR_PARSE);
            }
            context->seenRoot = true;
            if (c_markup_context_push_element (context, nameStart, nameEnd - nameStart) != 0) {
                c_free (names);
                c_free (values);
                return -1;
            }
            if (context->parser.startElement != NULL)
                context->parser.startElement ((CStringView){context->data + nameStart, nameEnd - nameStart}, names,
                                              values, attributeCount, context->userData);
            c_free (names);
            c_free (values);
            if (selfClosing) {
                if (context->parser.endElement != NULL)
                    context->parser.endElement ((CStringView){context->data + nameStart, nameEnd - nameStart},
                                                context->userData);
                --context->stackSize;
            }
            continue;
        }
    }
    context->parseOffset = offset;
    return 0;
}

int c_markup_context_parse (CMarkupContext* context, CStringView chunk)
{
    size_t required;
    size_t capacity;
    char*  data;

    if (context == NULL || (chunk.data == NULL && chunk.size != 0) || context->ended) {
        errno = EINVAL;
        return -1;
    }
    if (chunk.size > SIZE_MAX - context->size - 1) {
        errno = EOVERFLOW;
        return -1;
    }
    required = context->size + chunk.size + 1;
    if (required > context->capacity) {
        capacity = context->capacity == 0 ? 64 : context->capacity;
        while (capacity < required) {
            if (capacity > SIZE_MAX / 2) {
                capacity = required;
                break;
            }
            capacity *= 2;
        }
        data = c_realloc (context->data, capacity);
        if (data == NULL) {
            return -1;
        }
        context->data = data;
        context->capacity = capacity;
    }
    if (chunk.size != 0) {
        memcpy (context->data + context->size, chunk.data, chunk.size);
        context->size += chunk.size;
    }
    context->data[context->size] = '\0';
    if (context->error != 0)
        return -1;
    return c_markup_context_consume (context);
}

int c_markup_context_end_parse (CMarkupContext* context, size_t* errorOffset)
{
    size_t invalidOffset;

    if (context == NULL || context->ended) {
        errno = EINVAL;
        return -1;
    }
    context->ended = true;
    if (context->error != 0) {
        if (errorOffset != NULL)
            *errorOffset = context->errorOffset;
        errno = context->error == C_MARKUP_ERROR_INVALID_UTF8 ? EILSEQ : EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (c_string_view_from_data (context->data, context->size), &invalidOffset) != 0) {
        (void)c_markup_context_fail (context, invalidOffset, C_MARKUP_ERROR_INVALID_UTF8);
        if (errorOffset != NULL)
            *errorOffset = invalidOffset;
        return -1;
    }
    if (context->parseOffset < context->size || context->stackSize != 0 || !context->seenRoot) {
        if (errorOffset != NULL)
            *errorOffset = context->parseOffset;
        return c_markup_context_fail (context, context->parseOffset, C_MARKUP_ERROR_UNEXPECTED_EOF);
    }
    if (errorOffset != NULL)
        *errorOffset = context->size;
    return 0;
}

int c_markup_context_get_position (const CMarkupContext* context, size_t* offset, size_t* line, size_t* column)
{
    size_t position;
    size_t index;
    size_t currentLine = 1;
    size_t currentColumn = 1;

    if (context == NULL) {
        errno = EINVAL;
        return -1;
    }
    position = context->error != 0 ? context->errorOffset : context->parseOffset;
    for (index = 0; index < position && index < context->size; ++index) {
        if (context->data[index] == '\n') {
            ++currentLine;
            currentColumn = 1;
        } else {
            ++currentColumn;
        }
    }
    if (offset != NULL)
        *offset = position;
    if (line != NULL)
        *line = currentLine;
    if (column != NULL)
        *column = currentColumn;
    return 0;
}

int c_markup_context_get_offset (const CMarkupContext* context, size_t* offset)
{
    if (context == NULL || offset == NULL) {
        errno = EINVAL;
        return -1;
    }
    *offset = context->error != 0 ? context->errorOffset : context->parseOffset;
    return 0;
}

void* c_markup_context_get_user_data (const CMarkupContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return context->userData;
}

int c_markup_context_get_element (const CMarkupContext* context, CStringView* element)
{
    if (context == NULL || element == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (context->stackSize == 0) {
        *element = (CStringView){0};
        return 0;
    }
    *element = (CStringView){
        context->data + context->stack[context->stackSize - 1].start,
        context->stack[context->stackSize - 1].size,
    };
    return 0;
}

int c_markup_context_get_element_stack (const CMarkupContext* context, CStringView* elements, size_t capacity,
                                        size_t* count)
{
    size_t required;

    if (context == NULL || count == NULL || (capacity != 0 && elements == NULL)) {
        errno = EINVAL;
        return -1;
    }
    required = context->stackSize;
    *count = required;
    if (elements == NULL && capacity == 0)
        return 0;
    if (capacity < required) {
        errno = ERANGE;
        return -1;
    }
    for (size_t index = 0; index != required; ++index) {
        size_t stackIndex = required - index - 1;

        elements[index] = (CStringView){
            context->data + context->stack[stackIndex].start,
            context->stack[stackIndex].size,
        };
    }
    return 0;
}

void c_markup_context_free (CMarkupContext* context)
{
    if (context != NULL) {
        c_free (context->data);
        c_free (context->stack);
        c_free (context);
    }
}

int c_markup_escape_text (CStringView text, char* buffer, size_t capacity, size_t* required)
{
    static const char* replacements[] = {"&amp;", "&lt;", "&gt;", "&quot;", "&apos;"};
    size_t             needed = 0;
    size_t             offset;
    size_t             length;
    const char*        replacement;

    if ((text.data == NULL && text.size != 0) || required == NULL || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    for (offset = 0; offset < text.size; ++offset) {
        switch (text.data[offset]) {
        case '&':
            replacement = replacements[0];
            break;
        case '<':
            replacement = replacements[1];
            break;
        case '>':
            replacement = replacements[2];
            break;
        case '"':
            replacement = replacements[3];
            break;
        case '\'':
            replacement = replacements[4];
            break;
        default:
            replacement = NULL;
            break;
        }
        length = replacement == NULL ? 1 : strlen (replacement);
        if (needed > SIZE_MAX - length) {
            errno = EOVERFLOW;
            return -1;
        }
        needed += length;
    }
    *required = needed;
    if (capacity < needed) {
        errno = ERANGE;
        return -1;
    }
    needed = 0;
    for (offset = 0; offset < text.size; ++offset) {
        switch (text.data[offset]) {
        case '&':
            replacement = replacements[0];
            break;
        case '<':
            replacement = replacements[1];
            break;
        case '>':
            replacement = replacements[2];
            break;
        case '"':
            replacement = replacements[3];
            break;
        case '\'':
            replacement = replacements[4];
            break;
        default:
            replacement = NULL;
            break;
        }
        if (replacement == NULL) {
            buffer[needed++] = text.data[offset];
        } else {
            length = strlen (replacement);
            memcpy (buffer + needed, replacement, length);
            needed += length;
        }
    }
    return 0;
}

char* c_markup_vprintf_escaped (const char* format, va_list args)
{
    CString*    format1 = NULL;
    CString*    format2 = NULL;
    CString*    result = NULL;
    char*       output1 = NULL;
    char*       output2 = NULL;
    char*       data = NULL;
    size_t      size = 0;
    const char* scan;
    const char* out1;
    const char* out2;
    va_list     args1;
    va_list     args2;

    if (format == NULL) {
        errno = EINVAL;
        return NULL;
    }
    format1 = c_string_new (NULL);
    format2 = c_string_new (NULL);
    result = c_string_new (NULL);
    if (format1 == NULL || format2 == NULL || result == NULL)
        goto cleanup;
    scan = format;
    for (;;) {
        const char* after;
        const char* conversion = c_markup_find_conversion (scan, &after);

        if (conversion == NULL)
            break;
        if (c_string_append_length (format1, conversion, (size_t)(after - conversion)) != 0 ||
            c_string_append_char (format1, 'X') != 0 ||
            c_string_append_length (format2, conversion, (size_t)(after - conversion)) != 0 ||
            c_string_append_char (format2, 'Y') != 0)
            goto cleanup;
        scan = after;
    }
    va_copy (args1, args);
    output1 = c_strdup_vprintf (c_string_data (format1), args1);
    va_end (args1);
    if (output1 == NULL)
        goto cleanup;
    va_copy (args2, args);
    output2 = c_strdup_vprintf (c_string_data (format2), args2);
    va_end (args2);
    if (output2 == NULL)
        goto cleanup;

    scan = format;
    out1 = output1;
    out2 = output2;
    for (;;) {
        const char* after;
        const char* outputStart;
        const char* conversion = c_markup_find_conversion (scan, &after);

        if (conversion == NULL) {
            if (c_string_append_length (result, scan, (size_t)(after - scan)) != 0)
                goto cleanup;
            break;
        }
        if (c_string_append_length (result, scan, (size_t)(conversion - scan)) != 0)
            goto cleanup;
        outputStart = out1;
        while (*out1 != '\0' && *out1 == *out2) {
            ++out1;
            ++out2;
        }
        if (c_markup_append_escaped_text (result, outputStart, (size_t)(out1 - outputStart)) != 0)
            goto cleanup;
        scan = after;
        if (*out1 != '\0')
            ++out1;
        if (*out2 != '\0')
            ++out2;
    }
    if (c_string_free_to_data (result, &data, &size) != 0)
        data = NULL;
    result = NULL;

cleanup:
    c_string_free (format1);
    c_string_free (format2);
    c_string_free (result);
    c_free (output1);
    c_free (output2);
    return data;
}

char* c_markup_printf_escaped (const char* format, ...)
{
    char*   result;
    va_list args;

    if (format == NULL) {
        errno = EINVAL;
        return NULL;
    }
    va_start (args, format);
    result = c_markup_vprintf_escaped (format, args);
    va_end (args);
    return result;
}

static int c_markup_entity (CStringView text, size_t offset, uint32_t* value, size_t* consumed)
{
    size_t       end = offset + 1;
    size_t       index;
    uint64_t     number = 0;
    unsigned int base = 10;
    if (end >= text.size || text.data[offset] != '&') {
        errno = EINVAL;
        return -1;
    }
    while (end < text.size && text.data[end] != ';')
        ++end;
    if (end == text.size) {
        errno = EINVAL;
        return -1;
    }
    if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&amp;")))
        *value = '&';
    else if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&lt;")))
        *value = '<';
    else if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&gt;")))
        *value = '>';
    else if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&quot;")))
        *value = '"';
    else if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&apos;")))
        *value = '\'';
    else {
        index = offset + 1;
        if (index >= end || text.data[index++] != '#') {
            errno = EINVAL;
            return -1;
        }
        if (index < end && (text.data[index] == 'x' || text.data[index] == 'X')) {
            base = 16;
            ++index;
        }
        if (index == end) {
            errno = EINVAL;
            return -1;
        }
        for (; index < end; ++index) {
            unsigned int digit;
            if (text.data[index] >= '0' && text.data[index] <= '9')
                digit = (unsigned int)(text.data[index] - '0');
            else if (base == 16 && text.data[index] >= 'a' && text.data[index] <= 'f')
                digit = (unsigned int)(text.data[index] - 'a' + 10);
            else if (base == 16 && text.data[index] >= 'A' && text.data[index] <= 'F')
                digit = (unsigned int)(text.data[index] - 'A' + 10);
            else {
                errno = EINVAL;
                return -1;
            }
            if (number > (UINT32_MAX - digit) / base) {
                errno = ERANGE;
                return -1;
            }
            number = number * base + digit;
        }
        if (number == 0 || number > 0x10FFFF || (number >= 0xD800 && number <= 0xDFFF)) {
            errno = EINVAL;
            return -1;
        }
        *value = (uint32_t)number;
    }
    *consumed = end - offset + 1;
    return 0;
}

int c_markup_unescape_text (CStringView text, char* buffer, size_t capacity, size_t* required)
{
    size_t offset;
    size_t needed = 0;
    if ((text.data == NULL && text.size != 0) || required == NULL || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &offset) != 0)
        return -1;
    for (offset = 0; offset < text.size;) {
        uint32_t value;
        size_t   consumed;
        size_t   bytes;
        if (text.data[offset] == '&') {
            if (c_markup_entity (text, offset, &value, &consumed) != 0)
                return -1;
        } else if (c_utf8_next (text, offset, &consumed, &value) != 0) {
            return -1;
        }
        bytes = value < 0x80 ? 1 : value <= 0x7FF ? 2 : value <= 0xFFFF ? 3 : 4;
        if (needed > SIZE_MAX - bytes) {
            errno = EOVERFLOW;
            return -1;
        }
        needed += bytes;
        offset += consumed;
    }
    *required = needed;
    if (capacity < needed) {
        errno = ERANGE;
        return -1;
    }
    if (buffer == NULL)
        return 0;
    offset = 0;
    needed = 0;
    while (offset < text.size) {
        uint32_t value;
        size_t   consumed;
        if (text.data[offset] == '&') {
            if (c_markup_entity (text, offset, &value, &consumed) != 0)
                return -1;
        } else if (c_utf8_next (text, offset, &consumed, &value) != 0) {
            return -1;
        }
        if (value < 0x80)
            buffer[needed++] = (char)value;
        else if (value <= 0x7FF) {
            buffer[needed++] = (char)(0xC0 | (value >> 6));
            buffer[needed++] = (char)(0x80 | (value & 0x3F));
        } else if (value <= 0xFFFF) {
            buffer[needed++] = (char)(0xE0 | (value >> 12));
            buffer[needed++] = (char)(0x80 | ((value >> 6) & 0x3F));
            buffer[needed++] = (char)(0x80 | (value & 0x3F));
        } else {
            buffer[needed++] = (char)(0xF0 | (value >> 18));
            buffer[needed++] = (char)(0x80 | ((value >> 12) & 0x3F));
            buffer[needed++] = (char)(0x80 | ((value >> 6) & 0x3F));
            buffer[needed++] = (char)(0x80 | (value & 0x3F));
        }
        offset += consumed;
    }
    return 0;
}
