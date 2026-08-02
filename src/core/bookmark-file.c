#include "bookmark-file.h"

#include "markup.h"
#include "memory.h"
#include "string.h"
#include "uri.h"
#include "utf8.h"

#include <clib/string-util.h>

#include <errno.h>
#include <string.h>

typedef struct
{
    char*    uri;
    CString* title;
    CString* description;
} CBookmarkItem;

struct _CBookmarkFile
{
    CBookmarkItem* items;
    size_t         size;
    size_t         capacity;
};

static void c_bookmark_item_clear (CBookmarkItem* item)
{
    c_free (item->uri);
    c_string_free (item->title);
    c_string_free (item->description);
}

static void c_bookmark_clear (CBookmarkFile* bookmark)
{
    size_t index;
    for (index = 0; index < bookmark->size; ++index)
        c_bookmark_item_clear (&bookmark->items[index]);
    c_free (bookmark->items);
    bookmark->items = NULL;
    bookmark->size = 0;
    bookmark->capacity = 0;
}

static bool c_bookmark_equal (const char* text, CStringView view)
{
    return strlen (text) == view.size && (view.size == 0 || memcmp (text, view.data, view.size) == 0);
}

static CBookmarkItem* c_bookmark_find (CBookmarkFile* bookmark, CStringView uri)
{
    size_t index;
    for (index = 0; index < bookmark->size; ++index)
        if (c_bookmark_equal (bookmark->items[index].uri, uri))
            return &bookmark->items[index];
    return NULL;
}

static char* c_bookmark_dup (CStringView text)
{
    char* result = c_malloc (text.size + 1);
    if (result == NULL)
        return NULL;
    if (text.size != 0)
        memcpy (result, text.data, text.size);
    result[text.size] = '\0';
    return result;
}

static int c_bookmark_reserve (CBookmarkFile* bookmark, size_t capacity)
{
    CBookmarkItem* items;
    if (capacity <= bookmark->capacity)
        return 0;
    items = c_realloc_array (bookmark->items, capacity, sizeof (*items));
    if (items == NULL)
        return -1;
    bookmark->items = items;
    bookmark->capacity = capacity;
    return 0;
}

static int c_bookmark_add (CBookmarkFile* bookmark, CStringView uri, CBookmarkItem** result)
{
    CUri           parsed;
    size_t         errorOffset;
    size_t         capacity;
    CBookmarkItem* item;
    if (c_uri_parse (uri, &parsed, &errorOffset) != 0 || uri.size == 0) {
        errno = EINVAL;
        return -1;
    }
    item = c_bookmark_find (bookmark, uri);
    if (item != NULL) {
        *result = item;
        return 0;
    }
    if (bookmark->size == bookmark->capacity) {
        capacity = bookmark->capacity == 0 ? 4 : bookmark->capacity * 2;
        if (capacity < bookmark->capacity || c_bookmark_reserve (bookmark, capacity) != 0)
            return -1;
    }
    item = &bookmark->items[bookmark->size++];
    memset (item, 0, sizeof (*item));
    item->uri = c_bookmark_dup (uri);
    item->title = c_string_new (NULL);
    item->description = c_string_new (NULL);
    if (item->uri == NULL || item->title == NULL || item->description == NULL) {
        c_bookmark_item_clear (item);
        bookmark->size--;
        return -1;
    }
    *result = item;
    return 0;
}

static bool c_bookmark_name (CStringView left, const char* right)
{
    return left.size == strlen (right) && memcmp (left.data, right, left.size) == 0;
}

static int c_bookmark_append_decoded (CString* output, CStringView text)
{
    size_t index = 0;
    size_t end;
    while (index < text.size) {
        if (text.data[index] != '&') {
            end = index + 1;
            while (end < text.size && text.data[end] != '&')
                ++end;
            if (c_string_append_length (output, text.data + index, end - index) != 0)
                return -1;
            index = end;
        } else {
            end = index + 1;
            while (end < text.size && text.data[end] != ';' && end - index <= 6)
                ++end;
            if (end < text.size && text.data[end] == ';') {
                CStringView entity = {text.data + index, end - index + 1};
                char        value = 0;
                if (c_bookmark_name (entity, "&amp;"))
                    value = '&';
                else if (c_bookmark_name (entity, "&lt;"))
                    value = '<';
                else if (c_bookmark_name (entity, "&gt;"))
                    value = '>';
                else if (c_bookmark_name (entity, "&quot;"))
                    value = '"';
                else if (c_bookmark_name (entity, "&apos;"))
                    value = '\'';
                if (value != 0) {
                    if (c_string_append_char (output, value) != 0)
                        return -1;
                    index = end + 1;
                    continue;
                }
            }
            if (c_string_append_char (output, text.data[index++]) != 0)
                return -1;
        }
    }
    return 0;
}

typedef struct
{
    CBookmarkFile* bookmark;
    CBookmarkItem* current;
    int            field;
    int            error;
} CBookmarkParseContext;

static void c_bookmark_start (CStringView element, const CStringView* names, const CStringView* values, size_t count,
                              void* userData)
{
    CBookmarkParseContext* context = userData;
    size_t                 index;
    CString*               uri = NULL;
    if (c_bookmark_name (element, "bookmark")) {
        for (index = 0; index < count; ++index)
            if (c_bookmark_name (names[index], "href")) {
                uri = c_string_new (NULL);
                if (uri == NULL || c_bookmark_append_decoded (uri, values[index]) != 0 ||
                    c_bookmark_add (context->bookmark, c_string_view (uri), &context->current) != 0)
                    context->error = ENOMEM;
                c_string_free (uri);
                return;
            }
        context->error = EINVAL;
    } else if (c_bookmark_name (element, "title"))
        context->field = 1;
    else if (c_bookmark_name (element, "description"))
        context->field = 2;
}

static void c_bookmark_end (CStringView element, void* userData)
{
    CBookmarkParseContext* context = userData;
    if (c_bookmark_name (element, "title") || c_bookmark_name (element, "description"))
        context->field = 0;
    if (c_bookmark_name (element, "bookmark"))
        context->current = NULL;
}

static void c_bookmark_text (CStringView text, void* userData)
{
    CBookmarkParseContext* context = userData;
    CString*               output;
    if (context->current == NULL || context->field == 0)
        return;
    output = context->field == 1 ? context->current->title : context->current->description;
    if (c_bookmark_append_decoded (output, text) != 0)
        context->error = ENOMEM;
}

CBookmarkFile* c_bookmark_file_new (void)
{
    return c_calloc (1, sizeof (CBookmarkFile));
}

void c_bookmark_file_free (CBookmarkFile* bookmark)
{
    if (bookmark == NULL)
        return;
    c_bookmark_clear (bookmark);
    c_free (bookmark);
}

int c_bookmark_file_load (CBookmarkFile* bookmark, CStringView data, size_t* errorOffset)
{
    CBookmarkFile         parsed = {0};
    CBookmarkParseContext context = {&parsed, NULL, 0, 0};
    CMarkupParser         parser = {c_bookmark_start, c_bookmark_end, c_bookmark_text, NULL};
    int                   result;
    if (bookmark == NULL || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_markup_parse (data, &parser, &context, errorOffset);
    if (result != 0 || context.error != 0) {
        c_bookmark_clear (&parsed);
        if (result == 0) {
            errno = context.error;
            *errorOffset = data.size;
        }
        return -1;
    }
    c_bookmark_clear (bookmark);
    *bookmark = parsed;
    return 0;
}

int c_bookmark_file_add_item (CBookmarkFile* bookmark, CStringView uri)
{
    CBookmarkItem* item;
    if (bookmark == NULL || c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    return 0;
}

bool c_bookmark_file_has_item (const CBookmarkFile* bookmark, CStringView uri)
{
    return bookmark != NULL && c_bookmark_find ((CBookmarkFile*)bookmark, uri) != NULL;
}

size_t c_bookmark_file_size (const CBookmarkFile* bookmark)
{
    return bookmark == NULL ? 0 : bookmark->size;
}

int c_bookmark_file_get_uris (const CBookmarkFile* bookmark, char*** values, size_t* count)
{
    char** result;
    size_t index;

    if (bookmark == NULL || values == NULL || count == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_calloc_array (bookmark->size, sizeof (*result));
    if (bookmark->size != 0 && result == NULL)
        return -1;
    for (index = 0; index < bookmark->size; ++index) {
        result[index] = c_strdup (bookmark->items[index].uri);
        if (result[index] == NULL) {
            c_strv_free (result, index);
            return -1;
        }
    }
    *values = result;
    *count = bookmark->size;
    return 0;
}

static int c_bookmark_set_text (CBookmarkFile* bookmark, CStringView uri, CStringView text, bool title)
{
    CBookmarkItem* item;
    if (bookmark == NULL || !c_utf8_validate (uri) || !c_utf8_validate (text)) {
        errno = EILSEQ;
        return -1;
    }
    if (c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    return c_string_assign_length (title ? item->title : item->description, text.data, text.size);
}

int c_bookmark_file_set_title (CBookmarkFile* bookmark, CStringView uri, CStringView title)
{
    return c_bookmark_set_text (bookmark, uri, title, true);
}

int c_bookmark_file_set_description (CBookmarkFile* bookmark, CStringView uri, CStringView description)
{
    return c_bookmark_set_text (bookmark, uri, description, false);
}

static int c_bookmark_get_text (const CBookmarkFile* bookmark, CStringView uri, char** output, bool title)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    CString*       text;
    if (output == NULL) {
        errno = EINVAL;
        return -1;
    }
    *output = NULL;
    if (item == NULL) {
        errno = ENOENT;
        return -1;
    }
    text = title ? item->title : item->description;
    *output = c_bookmark_dup (c_string_view (text));
    return *output == NULL ? -1 : 0;
}

int c_bookmark_file_get_title (const CBookmarkFile* bookmark, CStringView uri, char** title)
{
    return c_bookmark_get_text (bookmark, uri, title, true);
}

int c_bookmark_file_get_description (const CBookmarkFile* bookmark, CStringView uri, char** description)
{
    return c_bookmark_get_text (bookmark, uri, description, false);
}

static int c_bookmark_append_escaped (CString* output, CStringView text)
{
    size_t required;
    char*  buffer;
    int    result;
    if (c_markup_escape_text (text, NULL, 0, &required) != 0 && errno != ERANGE)
        return -1;
    buffer = c_malloc (required + 1);
    if (buffer == NULL)
        return -1;
    result = c_markup_escape_text (text, buffer, required + 1, &required);
    if (result == 0)
        result = c_string_append_length (output, buffer, required);
    c_free (buffer);
    return result;
}

int c_bookmark_file_to_data (const CBookmarkFile* bookmark, char** data, size_t* size)
{
    CString* output;
    size_t   index;
    if (bookmark == NULL || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    output = c_string_new ("<xbel version=\"1.0\">\n");
    if (output == NULL)
        return -1;
    for (index = 0; index < bookmark->size; ++index) {
        if (c_string_append (output, "  <bookmark href=\"") != 0 ||
            c_bookmark_append_escaped (output, c_string_view_from_cstr (bookmark->items[index].uri)) != 0 ||
            c_string_append (output, "\">\n") != 0 || c_string_append (output, "    <title>") != 0 ||
            c_bookmark_append_escaped (output, c_string_view (bookmark->items[index].title)) != 0 ||
            c_string_append (output, "</title>\n") != 0 || c_string_append (output, "    <description>") != 0 ||
            c_bookmark_append_escaped (output, c_string_view (bookmark->items[index].description)) != 0 ||
            c_string_append (output, "</description>\n") != 0 || c_string_append (output, "  </bookmark>\n") != 0)
            goto fail;
    }
    if (c_string_append (output, "</xbel>\n") != 0)
        goto fail;
    return c_string_free_to_data (output, data, size);
fail:
    c_string_free (output);
    return -1;
}
