#include "bookmark-file.h"

#include "file.h"
#include "markup.h"
#include "memory.h"
#include "path.h"
#include "string-array.h"
#include "string.h"
#include "system-info.h"
#include "uri.h"
#include "utf8.h"

#include <clib/string-util.h>

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

CBookmarkFileError c_bookmark_file_error_from_errno (int error)
{
    switch (error) {
    case 0:
        return C_BOOKMARK_FILE_ERROR_NONE;
    case ENOENT:
        return C_BOOKMARK_FILE_ERROR_NOT_FOUND;
    case EILSEQ:
        return C_BOOKMARK_FILE_ERROR_PARSE;
    case ERANGE:
    case EOVERFLOW:
        return C_BOOKMARK_FILE_ERROR_RANGE;
    case ENOMEM:
        return C_BOOKMARK_FILE_ERROR_NOMEM;
    case EIO:
        return C_BOOKMARK_FILE_ERROR_IO;
    default:
        return C_BOOKMARK_FILE_ERROR_INVALID;
    }
}

typedef struct
{
    char*    name;
    char*    exec;
    unsigned count;
    int64_t  stamp;
} CBookmarkApplication;

typedef struct
{
    char*                 uri;
    CString*              title;
    CString*              description;
    CString*              mimeType;
    CString*              iconHref;
    CString*              iconMimeType;
    CStringArray*         groups;
    CBookmarkApplication* applications;
    size_t                applicationsSize;
    size_t                applicationsCapacity;
    bool                  privateFlag;
    int64_t               added;
    int64_t               modified;
    int64_t               visited;
} CBookmarkItem;

struct _CBookmarkFile
{
    CBookmarkItem* items;
    size_t         size;
    size_t         capacity;
    char*          rawData;
    size_t         rawSize;
    bool           preserveRaw;
};

static void c_bookmark_mark_dirty (CBookmarkFile* bookmark)
{
    if (bookmark != NULL)
        bookmark->preserveRaw = false;
}

static void c_bookmark_item_clear (CBookmarkItem* item)
{
    size_t index;
    c_free (item->uri);
    c_string_free (item->title);
    c_string_free (item->description);
    c_string_free (item->mimeType);
    c_string_free (item->iconHref);
    c_string_free (item->iconMimeType);
    c_string_array_free (item->groups);
    for (index = 0; index < item->applicationsSize; ++index) {
        c_free (item->applications[index].name);
        c_free (item->applications[index].exec);
    }
    c_free (item->applications);
}

static void c_bookmark_clear (CBookmarkFile* bookmark)
{
    size_t index;
    for (index = 0; index < bookmark->size; ++index)
        c_bookmark_item_clear (&bookmark->items[index]);
    c_free (bookmark->items);
    c_free (bookmark->rawData);
    bookmark->items = NULL;
    bookmark->size = 0;
    bookmark->capacity = 0;
    bookmark->rawData = NULL;
    bookmark->rawSize = 0;
    bookmark->preserveRaw = false;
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
    item->mimeType = c_string_new (NULL);
    item->iconHref = c_string_new (NULL);
    item->iconMimeType = c_string_new (NULL);
    item->groups = c_string_array_new ();
    if (item->uri == NULL || item->title == NULL || item->description == NULL || item->mimeType == NULL ||
        item->iconHref == NULL || item->iconMimeType == NULL || item->groups == NULL) {
        c_bookmark_item_clear (item);
        bookmark->size--;
        return -1;
    }
    c_bookmark_mark_dirty (bookmark);
    *result = item;
    return 0;
}

static CBookmarkApplication* c_bookmark_find_application (CBookmarkItem* item, CStringView name)
{
    size_t index;
    for (index = 0; index < item->applicationsSize; ++index)
        if (c_bookmark_equal (item->applications[index].name, name))
            return &item->applications[index];
    return NULL;
}

static int c_bookmark_parse_int64 (CStringView text, int64_t* value)
{
    char*     end;
    char*     copy;
    long long parsed;
    if (text.size == 0 || text.size > SIZE_MAX - 1)
        return -1;
    copy = c_bookmark_dup (text);
    if (copy == NULL)
        return -1;
    errno = 0;
    parsed = strtoll (copy, &end, 10);
    if (errno == ERANGE || *end != '\0') {
        c_free (copy);
        errno = EINVAL;
        return -1;
    }
    c_free (copy);
    *value = (int64_t)parsed;
    return 0;
}

static int c_bookmark_add_application (CBookmarkItem* item, CStringView name, CStringView exec, unsigned count,
                                       int64_t stamp)
{
    CBookmarkApplication* application;
    char*                 nameCopy;
    char*                 execCopy;
    size_t                capacity;
    if (name.size == 0 || !c_utf8_validate (name) || !c_utf8_validate (exec)) {
        errno = EINVAL;
        return -1;
    }
    application = c_bookmark_find_application (item, name);
    nameCopy = c_bookmark_dup (name);
    execCopy = c_bookmark_dup (exec);
    if (nameCopy == NULL || execCopy == NULL) {
        c_free (nameCopy);
        c_free (execCopy);
        return -1;
    }
    if (application == NULL) {
        if (item->applicationsSize == item->applicationsCapacity) {
            capacity = item->applicationsCapacity == 0 ? 2 : item->applicationsCapacity * 2;
            if (capacity < item->applicationsCapacity) {
                c_free (nameCopy);
                c_free (execCopy);
                errno = EOVERFLOW;
                return -1;
            }
            application = c_realloc_array (item->applications, capacity, sizeof (*application));
            if (application == NULL) {
                c_free (nameCopy);
                c_free (execCopy);
                return -1;
            }
            item->applications = application;
            item->applicationsCapacity = capacity;
        }
        application = &item->applications[item->applicationsSize++];
        memset (application, 0, sizeof (*application));
    } else {
        c_free (application->name);
        c_free (application->exec);
    }
    application->name = nameCopy;
    application->exec = execCopy;
    application->count = count;
    application->stamp = stamp;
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
    CString*               decoded = NULL;
    int64_t                parsed;
    unsigned               applicationCount = 0;
    int                    applicationStamp = 0;
    if (c_bookmark_name (element, "bookmark")) {
        for (index = 0; index < count; ++index)
            if (c_bookmark_name (names[index], "href")) {
                uri = c_string_new (NULL);
                if (uri == NULL || c_bookmark_append_decoded (uri, values[index]) != 0 ||
                    c_bookmark_add (context->bookmark, c_string_view (uri), &context->current) != 0)
                    context->error = ENOMEM;
                c_string_free (uri);
                if (context->current == NULL || context->error != 0)
                    return;
                for (index = 0; index < count; ++index) {
                    if (c_bookmark_name (names[index], "private"))
                        context->current->privateFlag =
                            c_bookmark_name (values[index], "yes") || c_bookmark_name (values[index], "true");
                    else if (c_bookmark_name (names[index], "mime-type")) {
                        decoded = c_string_new (NULL);
                        if (decoded == NULL || c_bookmark_append_decoded (decoded, values[index]) != 0 ||
                            c_string_assign_length (context->current->mimeType, c_string_view (decoded).data,
                                                    c_string_view (decoded).size) != 0)
                            context->error = ENOMEM;
                        c_string_free (decoded);
                    } else if (c_bookmark_name (names[index], "added")) {
                        if (c_bookmark_parse_int64 (values[index], &parsed) != 0)
                            context->error = EINVAL;
                        else
                            context->current->added = parsed;
                    } else if (c_bookmark_name (names[index], "modified")) {
                        if (c_bookmark_parse_int64 (values[index], &parsed) != 0)
                            context->error = EINVAL;
                        else
                            context->current->modified = parsed;
                    } else if (c_bookmark_name (names[index], "visited")) {
                        if (c_bookmark_parse_int64 (values[index], &parsed) != 0)
                            context->error = EINVAL;
                        else
                            context->current->visited = parsed;
                    }
                }
                return;
            }
        context->error = EINVAL;
    } else if (c_bookmark_name (element, "title"))
        context->field = 1;
    else if (c_bookmark_name (element, "description"))
        context->field = 2;
    else if (c_bookmark_name (element, "group"))
        context->field = 3;
    else if (c_bookmark_name (element, "application")) {
        CStringView name = {NULL, 0};
        CStringView exec = {NULL, 0};
        for (index = 0; index < count; ++index) {
            if (c_bookmark_name (names[index], "name"))
                name = values[index];
            else if (c_bookmark_name (names[index], "exec"))
                exec = values[index];
            else if (c_bookmark_name (names[index], "count")) {
                char*         end;
                char*         copy = c_bookmark_dup (values[index]);
                unsigned long parsedCount;
                if (copy == NULL) {
                    context->error = ENOMEM;
                    continue;
                }
                errno = 0;
                parsedCount = strtoul (copy, &end, 10);
                if (errno == ERANGE || *end != '\0' || parsedCount > UINT_MAX)
                    context->error = EINVAL;
                else
                    applicationCount = (unsigned)parsedCount;
                c_free (copy);
            } else if (c_bookmark_name (names[index], "stamp")) {
                if (c_bookmark_parse_int64 (values[index], &parsed) != 0)
                    context->error = EINVAL;
                else
                    applicationStamp = 1;
            }
        }
        if (context->current == NULL || name.data == NULL || exec.data == NULL || applicationStamp == 0 ||
            context->error != 0 ||
            c_bookmark_add_application (context->current, name, exec, applicationCount, parsed) != 0)
            context->error = context->error == 0 ? EINVAL : context->error;
    } else if (c_bookmark_name (element, "bookmark:icon") || c_bookmark_name (element, "icon")) {
        CStringView href = {NULL, 0};
        CStringView mimeType = {NULL, 0};
        CStringView storedMimeType;

        for (index = 0; index < count; ++index) {
            if (c_bookmark_name (names[index], "href"))
                href = values[index];
            else if (c_bookmark_name (names[index], "type"))
                mimeType = values[index];
        }
        storedMimeType =
            href.size != 0 && mimeType.size == 0 ? c_string_view_from_cstr ("application/octet-stream") : mimeType;
        if (context->current == NULL || href.data == NULL || !c_utf8_validate (href) || !c_utf8_validate (mimeType) ||
            c_string_assign_length (context->current->iconHref, href.data, href.size) != 0 ||
            c_string_assign_length (context->current->iconMimeType, storedMimeType.data, storedMimeType.size) != 0)
            context->error = context->error == 0 ? EINVAL : context->error;
    }
}

static void c_bookmark_end (CStringView element, void* userData)
{
    CBookmarkParseContext* context = userData;
    if (c_bookmark_name (element, "title") || c_bookmark_name (element, "description") ||
        c_bookmark_name (element, "group"))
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
    if (context->field == 3) {
        CString* group = c_string_new (NULL);
        if (group == NULL || c_bookmark_append_decoded (group, text) != 0 ||
            c_string_array_append (context->current->groups, c_string_view (group).data) != 0)
            context->error = ENOMEM;
        c_string_free (group);
        return;
    }
    output = context->field == 1 ? context->current->title : context->current->description;
    if (c_bookmark_append_decoded (output, text) != 0)
        context->error = ENOMEM;
}

CBookmarkFile* c_bookmark_file_new (void)
{
    return c_calloc (1, sizeof (CBookmarkFile));
}

CBookmarkFile* c_bookmark_file_copy (const CBookmarkFile* bookmark)
{
    CBookmarkFile* copy;
    char*          data = NULL;
    size_t         size = 0;
    size_t         errorOffset = 0;

    if (bookmark == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_bookmark_file_to_data (bookmark, &data, &size) != 0)
        return NULL;
    copy = c_bookmark_file_new ();
    if (copy == NULL) {
        c_free (data);
        return NULL;
    }
    if (c_bookmark_file_load (copy, (CStringView){data, size}, &errorOffset) != 0) {
        c_bookmark_file_free (copy);
        c_free (data);
        return NULL;
    }
    c_free (data);
    return copy;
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
    char*                 rawCopy = NULL;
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
    if (data.size != 0) {
        rawCopy = c_memdup (data.data, data.size);
        if (rawCopy == NULL) {
            c_bookmark_clear (&parsed);
            return -1;
        }
    }
    c_bookmark_clear (bookmark);
    *bookmark = parsed;
    bookmark->rawData = rawCopy;
    bookmark->rawSize = data.size;
    bookmark->preserveRaw = true;
    return 0;
}

int c_bookmark_file_load_from_file (CBookmarkFile* bookmark, const char* path, size_t* errorOffset)
{
    void*  data;
    size_t size;
    int    result;

    if (bookmark == NULL || path == NULL || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_file_read_all (path, &data, &size) != 0)
        return -1;
    result = c_bookmark_file_load (bookmark, c_string_view_from_data (data, size), errorOffset);
    c_free (data);
    return result;
}

int c_bookmark_file_load_from_data (CBookmarkFile* bookmark, CStringView data, size_t* errorOffset)
{
    return c_bookmark_file_load (bookmark, data, errorOffset);
}

int c_bookmark_file_load_from_data_dirs (CBookmarkFile* bookmark, const char* file, char** fullPath,
                                         size_t* errorOffset)
{
    const char* dataHome;
    const char* dataDirs;
    const char* start;
    const char* end;
    char*       directory;
    char*       candidate;
    size_t      length;
    int         result;
    char        separator;

    if (bookmark == NULL || file == NULL || file[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
    dataHome = getenv ("XDG_DATA_HOME");
    if (dataHome != NULL && dataHome[0] != '\0') {
        candidate = c_path_join (dataHome, file);
        if (candidate == NULL)
            return -1;
        result = c_bookmark_file_load_from_file (bookmark, candidate, errorOffset);
        if (result == 0 && fullPath != NULL) {
            *fullPath = c_strdup (candidate);
            if (*fullPath == NULL) {
                c_free (candidate);
                return -1;
            }
        }
        c_free (candidate);
        if (result == 0 || errno != ENOENT)
            return result;
    }
    dataDirs = getenv ("XDG_DATA_DIRS");
#if defined(_WIN32)
    separator = ';';
    if (dataDirs == NULL || dataDirs[0] == '\0') {
        errno = ENOENT;
        return -1;
    }
#else
    separator = ':';
    if (dataDirs == NULL || dataDirs[0] == '\0')
        dataDirs = "/usr/local/share:/usr/share";
#endif
    start = dataDirs;
    for (;;) {
        end = strchr (start, separator);
        length = end == NULL ? strlen (start) : (size_t)(end - start);
        if (length != 0) {
            directory = c_malloc (length + 1);
            if (directory == NULL)
                return -1;
            memcpy (directory, start, length);
            directory[length] = '\0';
            candidate = c_path_join (directory, file);
            c_free (directory);
            if (candidate == NULL)
                return -1;
            result = c_bookmark_file_load_from_file (bookmark, candidate, errorOffset);
            if (result == 0 && fullPath != NULL) {
                *fullPath = c_strdup (candidate);
                if (*fullPath == NULL) {
                    c_free (candidate);
                    return -1;
                }
            }
            c_free (candidate);
            if (result == 0 || errno != ENOENT)
                return result;
        }
        if (end == NULL)
            break;
        start = end + 1;
    }
    errno = ENOENT;
    return -1;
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

size_t c_bookmark_file_get_size (const CBookmarkFile* bookmark)
{
    return c_bookmark_file_size (bookmark);
}

int c_bookmark_file_get_uris (const CBookmarkFile* bookmark, char*** values, size_t* count)
{
    char** result;
    size_t index;

    if (bookmark == NULL || values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (bookmark->size == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    result = c_calloc_array (bookmark->size + 1, sizeof (*result));
    if (result == NULL)
        return -1;
    for (index = 0; index < bookmark->size; ++index) {
        result[index] = c_strdup (bookmark->items[index].uri);
        if (result[index] == NULL) {
            c_strv_free (result, index);
            return -1;
        }
    }
    *values = result;
    if (count != NULL)
        *count = bookmark->size;
    return 0;
}

static int c_bookmark_set_text (CBookmarkFile* bookmark, CStringView uri, CStringView text, bool title)
{
    CBookmarkItem* item;
    int            result;
    if (bookmark == NULL || !c_utf8_validate (uri) || !c_utf8_validate (text)) {
        errno = EILSEQ;
        return -1;
    }
    if (c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    result = c_string_assign_length (title ? item->title : item->description, text.data, text.size);
    if (result == 0)
        c_bookmark_mark_dirty (bookmark);
    return result;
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

static CBookmarkItem* c_bookmark_require_item (CBookmarkFile* bookmark, CStringView uri)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find (bookmark, uri);
    if (item == NULL)
        errno = ENOENT;
    return item;
}

int c_bookmark_file_set_mime_type (CBookmarkFile* bookmark, CStringView uri, CStringView mimeType)
{
    CBookmarkItem* item;
    int            result;
    if (!c_utf8_validate (mimeType)) {
        errno = EILSEQ;
        return -1;
    }
    if (bookmark == NULL || c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    result = c_string_assign_length (item->mimeType, mimeType.data, mimeType.size);
    if (result == 0)
        c_bookmark_mark_dirty (bookmark);
    return result;
}

int c_bookmark_file_get_mime_type (const CBookmarkFile* bookmark, CStringView uri, char** mimeType)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    if (mimeType == NULL) {
        errno = EINVAL;
        return -1;
    }
    *mimeType = NULL;
    if (item == NULL || c_string_view (item->mimeType).size == 0) {
        errno = ENOENT;
        return -1;
    }
    *mimeType = c_bookmark_dup (c_string_view (item->mimeType));
    return *mimeType == NULL ? -1 : 0;
}

int c_bookmark_file_set_icon (CBookmarkFile* bookmark, CStringView uri, CStringView href, CStringView mimeType)
{
    CBookmarkItem* item;
    CStringView    storedMimeType = mimeType;

    if (!c_utf8_validate (href) || !c_utf8_validate (mimeType)) {
        errno = EILSEQ;
        return -1;
    }
    if (bookmark == NULL || c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    if (href.size != 0 && mimeType.size == 0)
        storedMimeType = c_string_view_from_cstr ("application/octet-stream");
    if (c_string_assign_length (item->iconHref, href.data, href.size) != 0 ||
        c_string_assign_length (item->iconMimeType, storedMimeType.data, storedMimeType.size) != 0)
        return -1;
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

int c_bookmark_file_get_icon (const CBookmarkFile* bookmark, CStringView uri, char** href, char** mimeType)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    char*          hrefCopy = NULL;
    char*          mimeTypeCopy = NULL;

    if (href != NULL)
        *href = NULL;
    if (mimeType != NULL)
        *mimeType = NULL;
    if (item == NULL || c_string_view (item->iconHref).size == 0) {
        errno = ENOENT;
        return -1;
    }
    if (href != NULL) {
        hrefCopy = c_bookmark_dup (c_string_view (item->iconHref));
        if (hrefCopy == NULL)
            return -1;
    }
    if (mimeType != NULL) {
        mimeTypeCopy = c_bookmark_dup (c_string_view (item->iconMimeType));
        if (mimeTypeCopy == NULL) {
            c_free (hrefCopy);
            return -1;
        }
    }
    if (href != NULL)
        *href = hrefCopy;
    if (mimeType != NULL)
        *mimeType = mimeTypeCopy;
    return 0;
}

int c_bookmark_file_set_app_info (CBookmarkFile* bookmark, CStringView uri, CStringView name, CStringView exec,
                                  unsigned count, int64_t stamp)
{
    CBookmarkItem* item;
    if (count == 0)
        return c_bookmark_file_remove_application (bookmark, uri, name);
    if (bookmark == NULL || c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    if (c_bookmark_add_application (item, name, exec, count, stamp) != 0)
        return -1;
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

int c_bookmark_file_get_app_info (const CBookmarkFile* bookmark, CStringView uri, CStringView name, char** exec,
                                  unsigned* count, int64_t* stamp)
{
    CBookmarkItem*        item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    CBookmarkApplication* application;
    char*                 execCopy = NULL;

    if (exec != NULL)
        *exec = NULL;
    if (item == NULL) {
        errno = ENOENT;
        return -1;
    }
    application = c_bookmark_find_application (item, name);
    if (application == NULL) {
        errno = ENOENT;
        return -1;
    }
    if (exec != NULL) {
        execCopy = c_strdup (application->exec);
        if (execCopy == NULL)
            return -1;
    }
    if (exec != NULL)
        *exec = execCopy;
    if (count != NULL)
        *count = application->count;
    if (stamp != NULL)
        *stamp = application->stamp;
    return 0;
}

int c_bookmark_file_set_application_info (CBookmarkFile* bookmark, CStringView uri, CStringView name, CStringView exec,
                                          unsigned count, int64_t stamp)
{
    return c_bookmark_file_set_app_info (bookmark, uri, name, exec, count, stamp);
}

int c_bookmark_file_get_application_info (const CBookmarkFile* bookmark, CStringView uri, CStringView name, char** exec,
                                          unsigned* count, int64_t* stamp)
{
    return c_bookmark_file_get_app_info (bookmark, uri, name, exec, count, stamp);
}

int c_bookmark_file_set_application_info_date_time (CBookmarkFile* bookmark, CStringView uri, CStringView name,
                                                    CStringView exec, unsigned count, const CDateTime* stamp)
{
    int64_t unixSeconds;

    if (stamp == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_to_unix_seconds (stamp, &unixSeconds) != 0)
        return -1;
    return c_bookmark_file_set_application_info (bookmark, uri, name, exec, count, unixSeconds);
}

int c_bookmark_file_get_application_info_date_time (const CBookmarkFile* bookmark, CStringView uri, CStringView name,
                                                    char** exec, unsigned* count, CDateTime* stamp)
{
    CDateTime stampValue;
    char*     execValue = NULL;
    unsigned  countValue;
    int64_t   unixSeconds;

    if (c_bookmark_file_get_application_info (bookmark, uri, name, exec == NULL ? NULL : &execValue,
                                              count == NULL ? NULL : &countValue,
                                              stamp == NULL ? NULL : &unixSeconds) != 0)
        return -1;
    if (stamp != NULL && c_datetime_from_unix_seconds (&stampValue, unixSeconds) != 0) {
        c_free (execValue);
        return -1;
    }
    if (exec != NULL)
        *exec = execValue;
    if (count != NULL)
        *count = countValue;
    if (stamp != NULL)
        *stamp = stampValue;
    return 0;
}

static int c_bookmark_default_application (CStringView name, CStringView exec, char** defaultName, char** defaultExec,
                                           CStringView* resolvedName, CStringView* resolvedExec)
{
    char* programName = NULL;

    *defaultName = NULL;
    *defaultExec = NULL;
    if (name.data != NULL && name.size != 0) {
        *resolvedName = name;
    } else {
        if (c_system_get_application_name (defaultName) != 0 && c_system_get_program_name (defaultName) != 0) {
            *defaultName = c_strdup ("clib");
            if (*defaultName == NULL)
                return -1;
        }
        *resolvedName = c_string_view_from_cstr (*defaultName);
    }
    if (exec.data != NULL && exec.size != 0) {
        *resolvedExec = exec;
        return 0;
    }
    if (c_system_get_program_name (&programName) != 0)
        programName = c_bookmark_dup (*resolvedName);
    if (programName == NULL)
        return -1;
    *defaultExec = c_strconcat (programName, " %u", NULL);
    c_free (programName);
    if (*defaultExec == NULL)
        return -1;
    *resolvedExec = c_string_view_from_cstr (*defaultExec);
    return 0;
}

static int c_bookmark_current_unix_seconds (int64_t* value)
{
    CDateTime now;

    if (c_datetime_now_utc (&now) != 0)
        return -1;
    return c_datetime_to_unix_seconds (&now, value);
}

int c_bookmark_file_add_application (CBookmarkFile* bookmark, CStringView uri, CStringView name, CStringView exec)
{
    CStringView resolvedName;
    CStringView resolvedExec;
    char*       defaultName = NULL;
    char*       defaultExec = NULL;
    char*       oldExec = NULL;
    unsigned    count = 0;
    int64_t     stamp = 0;
    int         result;

    if (c_bookmark_default_application (name, exec, &defaultName, &defaultExec, &resolvedName, &resolvedExec) != 0)
        return -1;
    result = c_bookmark_file_get_app_info (bookmark, uri, resolvedName, &oldExec, &count, &stamp);
    if (result != 0 && errno != ENOENT)
        goto fail;
    if (result == 0) {
        c_free (oldExec);
        if (count == UINT_MAX) {
            errno = EOVERFLOW;
            goto fail;
        }
        ++count;
    } else {
        count = 1;
    }
    if (c_bookmark_current_unix_seconds (&stamp) != 0)
        goto fail;
    result = c_bookmark_file_set_app_info (bookmark, uri, resolvedName, resolvedExec, count, stamp);
    c_free (defaultName);
    c_free (defaultExec);
    return result;

fail:
    c_free (defaultName);
    c_free (defaultExec);
    return -1;
}

bool c_bookmark_file_has_application (const CBookmarkFile* bookmark, CStringView uri, CStringView name)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    return item != NULL && c_bookmark_find_application (item, name) != NULL;
}

static int c_bookmark_copy_strings (const char* const* values, size_t count, char*** output, size_t* outputCount)
{
    char** result = c_calloc_array (count + 1, sizeof (*result));
    size_t index;
    if (result == NULL)
        return -1;
    for (index = 0; index < count; ++index) {
        result[index] = c_strdup (values[index]);
        if (result[index] == NULL) {
            c_strv_free (result, index);
            return -1;
        }
    }
    *output = result;
    if (outputCount != NULL)
        *outputCount = count;
    return 0;
}

int c_bookmark_file_get_applications (const CBookmarkFile* bookmark, CStringView uri, char*** values, size_t* count)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    const char**   names;
    size_t         index;
    int            result;
    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (item == NULL) {
        errno = ENOENT;
        return -1;
    }
    names = c_malloc_array (item->applicationsSize == 0 ? 1 : item->applicationsSize, sizeof (*names));
    if (names == NULL)
        return -1;
    for (index = 0; index < item->applicationsSize; ++index)
        names[index] = item->applications[index].name;
    result = c_bookmark_copy_strings (names, item->applicationsSize, values, count);
    c_free (names);
    return result;
}

int c_bookmark_file_remove_application (CBookmarkFile* bookmark, CStringView uri, CStringView name)
{
    CBookmarkItem*        item = c_bookmark_require_item (bookmark, uri);
    CBookmarkApplication* application;
    size_t                index;
    if (item == NULL)
        return -1;
    application = c_bookmark_find_application (item, name);
    if (application == NULL) {
        errno = ENOENT;
        return -1;
    }
    c_free (application->name);
    c_free (application->exec);
    index = (size_t)(application - item->applications);
    memmove (application, application + 1, (item->applicationsSize - index - 1) * sizeof (*application));
    item->applicationsSize--;
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

int c_bookmark_file_add_group (CBookmarkFile* bookmark, CStringView uri, CStringView group)
{
    CBookmarkItem* item;
    size_t         index;
    if (group.size == 0 || !c_utf8_validate (group)) {
        errno = EINVAL;
        return -1;
    }
    if (bookmark == NULL || c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    for (index = 0; index < c_string_array_size (item->groups); ++index)
        if (c_bookmark_equal (c_string_array_get (item->groups, index), group))
            return 0;
    {
        char* copy = c_bookmark_dup (group);
        if (copy == NULL)
            return -1;
        if (c_string_array_append_take (item->groups, copy) != 0) {
            c_free (copy);
            return -1;
        }
    }
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

int c_bookmark_file_set_groups (CBookmarkFile* bookmark, CStringView uri, const char* const* groups, size_t count)
{
    CBookmarkItem* item;
    CStringArray*  replacement;
    size_t         index;

    if (bookmark == NULL || (groups == NULL && count != 0)) {
        errno = EINVAL;
        return -1;
    }
    replacement = c_string_array_new ();
    if (replacement == NULL)
        return -1;
    for (index = 0; index < count; ++index) {
        CStringView group;
        if (groups[index] == NULL) {
            c_string_array_free (replacement);
            errno = EINVAL;
            return -1;
        }
        group = c_string_view_from_cstr (groups[index]);
        if (group.size == 0 || !c_utf8_validate (group) || c_string_array_append (replacement, groups[index]) != 0) {
            c_string_array_free (replacement);
            return -1;
        }
    }
    item = c_bookmark_find (bookmark, uri);
    if (item == NULL && c_bookmark_add (bookmark, uri, &item) != 0) {
        c_string_array_free (replacement);
        return -1;
    }
    c_string_array_free (item->groups);
    item->groups = replacement;
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

bool c_bookmark_file_has_group (const CBookmarkFile* bookmark, CStringView uri, CStringView group)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    size_t         index;
    if (item == NULL)
        return false;
    for (index = 0; index < c_string_array_size (item->groups); ++index)
        if (c_bookmark_equal (c_string_array_get (item->groups, index), group))
            return true;
    return false;
}

int c_bookmark_file_get_groups (const CBookmarkFile* bookmark, CStringView uri, char*** values, size_t* count)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    size_t         index;
    const char**   source;
    int            result;
    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (item == NULL) {
        errno = ENOENT;
        return -1;
    }
    source = c_malloc_array (c_string_array_size (item->groups) == 0 ? 1 : c_string_array_size (item->groups),
                             sizeof (*source));
    if (source == NULL)
        return -1;
    for (index = 0; index < c_string_array_size (item->groups); ++index)
        source[index] = c_string_array_get (item->groups, index);
    result = c_bookmark_copy_strings (source, c_string_array_size (item->groups), values, count);
    c_free (source);
    return result;
}

int c_bookmark_file_remove_group (CBookmarkFile* bookmark, CStringView uri, CStringView group)
{
    CBookmarkItem* item = c_bookmark_require_item (bookmark, uri);
    CStringArray*  replacement;
    size_t         index;
    if (item == NULL)
        return -1;
    for (index = 0; index < c_string_array_size (item->groups); ++index)
        if (c_bookmark_equal (c_string_array_get (item->groups, index), group)) {
            replacement = c_string_array_new ();
            if (replacement == NULL)
                return -1;
            for (size_t copyIndex = 0; copyIndex < c_string_array_size (item->groups); ++copyIndex)
                if (copyIndex != index &&
                    c_string_array_append (replacement, c_string_array_get (item->groups, copyIndex)) != 0) {
                    c_string_array_free (replacement);
                    return -1;
                }
            c_string_array_free (item->groups);
            item->groups = replacement;
            c_bookmark_mark_dirty (bookmark);
            return 0;
        }
    errno = ENOENT;
    return -1;
}

int c_bookmark_file_set_private (CBookmarkFile* bookmark, CStringView uri, bool value)
{
    CBookmarkItem* item;
    if (bookmark == NULL || c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    item->privateFlag = value;
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

int c_bookmark_file_get_private (const CBookmarkFile* bookmark, CStringView uri, bool* value)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (item == NULL)
        return -1;
    *value = item->privateFlag;
    return 0;
}

int c_bookmark_file_set_is_private (CBookmarkFile* bookmark, CStringView uri, bool value)
{
    return c_bookmark_file_set_private (bookmark, uri, value);
}

int c_bookmark_file_get_is_private (const CBookmarkFile* bookmark, CStringView uri, bool* value)
{
    return c_bookmark_file_get_private (bookmark, uri, value);
}

int c_bookmark_file_remove_item (CBookmarkFile* bookmark, CStringView uri)
{
    CBookmarkItem* item;
    size_t         index;
    if (bookmark == NULL) {
        errno = ENOENT;
        return -1;
    }
    item = c_bookmark_find (bookmark, uri);
    if (item == NULL) {
        errno = ENOENT;
        return -1;
    }
    index = (size_t)(item - bookmark->items);
    c_bookmark_item_clear (item);
    memmove (item, item + 1, (bookmark->size - index - 1) * sizeof (*item));
    bookmark->size--;
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

int c_bookmark_file_move_item (CBookmarkFile* bookmark, CStringView uri, CStringView newUri)
{
    CBookmarkItem* item;
    CUri           parsed;
    size_t         errorOffset;
    char*          replacement;

    if (newUri.data == NULL && newUri.size == 0)
        return c_bookmark_file_remove_item (bookmark, uri);

    if (bookmark == NULL || uri.size == 0 || newUri.size == 0 || !c_utf8_validate (newUri) ||
        c_uri_parse (newUri, &parsed, &errorOffset) != 0) {
        errno = EINVAL;
        return -1;
    }
    item = c_bookmark_find (bookmark, uri);
    if (item == NULL) {
        errno = ENOENT;
        return -1;
    }
    if (c_bookmark_find (bookmark, newUri) != NULL) {
        errno = EEXIST;
        return -1;
    }
    replacement = c_bookmark_dup (newUri);
    if (replacement == NULL)
        return -1;
    c_free (item->uri);
    item->uri = replacement;
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

static int c_bookmark_set_time (CBookmarkFile* bookmark, CStringView uri, int64_t value, int field)
{
    CBookmarkItem* item;
    if (bookmark == NULL || c_bookmark_add (bookmark, uri, &item) != 0)
        return -1;
    if (field == 0)
        item->added = value;
    else if (field == 1)
        item->modified = value;
    else
        item->visited = value;
    c_bookmark_mark_dirty (bookmark);
    return 0;
}

static int c_bookmark_get_time (const CBookmarkFile* bookmark, CStringView uri, int64_t* value, int field)
{
    CBookmarkItem* item = bookmark == NULL ? NULL : c_bookmark_find ((CBookmarkFile*)bookmark, uri);
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (item == NULL)
        return -1;
    *value = field == 0 ? item->added : (field == 1 ? item->modified : item->visited);
    return 0;
}

int c_bookmark_file_set_added (CBookmarkFile* bookmark, CStringView uri, int64_t value)
{
    return c_bookmark_set_time (bookmark, uri, value, 0);
}

int c_bookmark_file_set_modified (CBookmarkFile* bookmark, CStringView uri, int64_t value)
{
    return c_bookmark_set_time (bookmark, uri, value, 1);
}

int c_bookmark_file_set_visited (CBookmarkFile* bookmark, CStringView uri, int64_t value)
{
    return c_bookmark_set_time (bookmark, uri, value, 2);
}

int c_bookmark_file_get_added (const CBookmarkFile* bookmark, CStringView uri, int64_t* value)
{
    return c_bookmark_get_time (bookmark, uri, value, 0);
}

int c_bookmark_file_get_modified (const CBookmarkFile* bookmark, CStringView uri, int64_t* value)
{
    return c_bookmark_get_time (bookmark, uri, value, 1);
}

int c_bookmark_file_get_visited (const CBookmarkFile* bookmark, CStringView uri, int64_t* value)
{
    return c_bookmark_get_time (bookmark, uri, value, 2);
}

static int c_bookmark_set_date_time (CBookmarkFile* bookmark, CStringView uri, const CDateTime* value, int field)
{
    int64_t unixSeconds;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_to_unix_seconds (value, &unixSeconds) != 0)
        return -1;
    return c_bookmark_set_time (bookmark, uri, unixSeconds, field);
}

static int c_bookmark_get_date_time (const CBookmarkFile* bookmark, CStringView uri, CDateTime* value, int field)
{
    int64_t unixSeconds;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_bookmark_get_time (bookmark, uri, &unixSeconds, field) != 0)
        return -1;
    return c_datetime_from_unix_seconds (value, unixSeconds);
}

int c_bookmark_file_set_added_date_time (CBookmarkFile* bookmark, CStringView uri, const CDateTime* value)
{
    return c_bookmark_set_date_time (bookmark, uri, value, 0);
}

int c_bookmark_file_set_modified_date_time (CBookmarkFile* bookmark, CStringView uri, const CDateTime* value)
{
    return c_bookmark_set_date_time (bookmark, uri, value, 1);
}

int c_bookmark_file_set_visited_date_time (CBookmarkFile* bookmark, CStringView uri, const CDateTime* value)
{
    return c_bookmark_set_date_time (bookmark, uri, value, 2);
}

int c_bookmark_file_get_added_date_time (const CBookmarkFile* bookmark, CStringView uri, CDateTime* value)
{
    return c_bookmark_get_date_time (bookmark, uri, value, 0);
}

int c_bookmark_file_get_modified_date_time (const CBookmarkFile* bookmark, CStringView uri, CDateTime* value)
{
    return c_bookmark_get_date_time (bookmark, uri, value, 1);
}

int c_bookmark_file_get_visited_date_time (const CBookmarkFile* bookmark, CStringView uri, CDateTime* value)
{
    return c_bookmark_get_date_time (bookmark, uri, value, 2);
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

static int c_bookmark_append_number (CString* output, int64_t value)
{
    char buffer[32];
    int  size = snprintf (buffer, sizeof (buffer), "%" PRId64, value);
    return size < 0 || (size_t)size >= sizeof (buffer) ? -1 : c_string_append_length (output, buffer, (size_t)size);
}

int c_bookmark_file_to_data (const CBookmarkFile* bookmark, char** data, size_t* size)
{
    CString* output;
    size_t   index;
    bool     hasIcon = false;
    if (bookmark == NULL || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    *data = NULL;
    *size = 0;
    if (bookmark->preserveRaw) {
        *data = c_malloc (bookmark->rawSize + 1);
        if (*data == NULL)
            return -1;
        if (bookmark->rawSize != 0)
            memcpy (*data, bookmark->rawData, bookmark->rawSize);
        (*data)[bookmark->rawSize] = '\0';
        *size = bookmark->rawSize;
        return 0;
    }
    for (index = 0; index < bookmark->size; ++index)
        if (c_string_view (bookmark->items[index].iconHref).size != 0) {
            hasIcon = true;
            break;
        }
    output = c_string_new (hasIcon ? "<xbel version=\"1.0\" xmlns:bookmark=\"http://www.gnome.org/bookmark/1.0\">\n"
                                   : "<xbel version=\"1.0\">\n");
    if (output == NULL)
        return -1;
    for (index = 0; index < bookmark->size; ++index) {
        if (c_string_append (output, "  <bookmark href=\"") != 0 ||
            c_bookmark_append_escaped (output, c_string_view_from_cstr (bookmark->items[index].uri)) != 0 ||
            c_string_append (output, "\"") != 0 ||
            c_string_append (output, bookmark->items[index].privateFlag ? " private=\"yes\"" : "") != 0 ||
            c_string_append (output, " added=\"") != 0 ||
            c_bookmark_append_number (output, bookmark->items[index].added) != 0 ||
            c_string_append (output, "\" modified=\"") != 0 ||
            c_bookmark_append_number (output, bookmark->items[index].modified) != 0 ||
            c_string_append (output, "\" visited=\"") != 0 ||
            c_bookmark_append_number (output, bookmark->items[index].visited) != 0 ||
            (c_string_view (bookmark->items[index].mimeType).size != 0 &&
             (c_string_append (output, "\" mime-type=\"") != 0 ||
              c_bookmark_append_escaped (output, c_string_view (bookmark->items[index].mimeType)) != 0)) ||
            c_string_append (output, "\">\n") != 0 || c_string_append (output, "    <title>") != 0 ||
            c_bookmark_append_escaped (output, c_string_view (bookmark->items[index].title)) != 0 ||
            c_string_append (output, "</title>\n") != 0 || c_string_append (output, "    <description>") != 0 ||
            c_bookmark_append_escaped (output, c_string_view (bookmark->items[index].description)) != 0 ||
            c_string_append (output, "</description>\n") != 0)
            goto fail;
        if (c_string_view (bookmark->items[index].iconHref).size != 0 &&
            (c_string_append (output, "    <info><metadata><bookmark:icon href=\"") != 0 ||
             c_bookmark_append_escaped (output, c_string_view (bookmark->items[index].iconHref)) != 0 ||
             c_string_append (output, "\" type=\"") != 0 ||
             c_bookmark_append_escaped (output, c_string_view (bookmark->items[index].iconMimeType)) != 0 ||
             c_string_append (output, "\"/></metadata></info>\n") != 0))
            goto fail;
        for (size_t groupIndex = 0; groupIndex < c_string_array_size (bookmark->items[index].groups); ++groupIndex)
            if (c_string_append (output, "    <group>") != 0 ||
                c_bookmark_append_escaped (output, c_string_view_from_cstr (c_string_array_get (
                                                       bookmark->items[index].groups, groupIndex))) != 0 ||
                c_string_append (output, "</group>\n") != 0)
                goto fail;
        for (size_t appIndex = 0; appIndex < bookmark->items[index].applicationsSize; ++appIndex) {
            CBookmarkApplication* application = &bookmark->items[index].applications[appIndex];
            if (c_string_append (output, "    <application name=\"") != 0 ||
                c_bookmark_append_escaped (output, c_string_view_from_cstr (application->name)) != 0 ||
                c_string_append (output, "\" exec=\"") != 0 ||
                c_bookmark_append_escaped (output, c_string_view_from_cstr (application->exec)) != 0 ||
                c_string_append (output, "\" count=\"") != 0 ||
                c_bookmark_append_number (output, application->count) != 0 ||
                c_string_append (output, "\" stamp=\"") != 0 ||
                c_bookmark_append_number (output, application->stamp) != 0 || c_string_append (output, "\"/>\n") != 0)
                goto fail;
        }
        if (c_string_append (output, "  </bookmark>\n") != 0)
            goto fail;
    }
    if (c_string_append (output, "</xbel>\n") != 0)
        goto fail;
    return c_string_free_to_data (output, data, size);
fail:
    c_string_free (output);
    return -1;
}

int c_bookmark_file_save_to_file (const CBookmarkFile* bookmark, const char* path)
{
    char*  data;
    size_t size;
    int    result;

    if (bookmark == NULL || path == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_bookmark_file_to_data (bookmark, &data, &size) != 0)
        return -1;
    result = c_file_write_all_atomic (path, data, size);
    c_free (data);
    return result;
}

int c_bookmark_file_to_file (const CBookmarkFile* bookmark, const char* path)
{
    return c_bookmark_file_save_to_file (bookmark, path);
}
