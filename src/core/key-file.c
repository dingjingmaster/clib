#include "key-file.h"

#include "bytes.h"
#include "file.h"
#include "memory.h"
#include "path.h"
#include "ref-count.h"
#include "string.h"
#include "utf8.h"

#include <clib/ascii.h>
#include <clib/string-util.h>
#include <clib/system-info.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

CKeyFileError c_key_file_error_from_errno (int error)
{
    switch (error) {
    case 0:
        return C_KEY_FILE_ERROR_NONE;
    case ENOENT:
        return C_KEY_FILE_ERROR_NOT_FOUND;
    case EILSEQ:
        return C_KEY_FILE_ERROR_PARSE;
    case ERANGE:
    case EOVERFLOW:
        return C_KEY_FILE_ERROR_RANGE;
    case ENOMEM:
        return C_KEY_FILE_ERROR_NOMEM;
    case EIO:
        return C_KEY_FILE_ERROR_IO;
    default:
        return C_KEY_FILE_ERROR_INVALID;
    }
}

typedef struct
{
    char* key;
    char* value;
    char* comment;
} CKeyEntry;

typedef struct
{
    char*      name;
    char*      comment;
    CKeyEntry* entries;
    size_t     size;
    size_t     capacity;
} CKeyGroup;

struct _CKeyFile
{
    CAtomicRefCount references;
    CKeyGroup*      groups;
    size_t          size;
    size_t          capacity;
    char*           rawData;
    size_t          rawSize;
    bool            preserveRaw;
    char            listSeparator;
};

static void c_key_group_clear (CKeyGroup* group)
{
    size_t index;
    if (group == NULL)
        return;
    c_free (group->name);
    c_free (group->comment);
    for (index = 0; index < group->size; index++) {
        c_free (group->entries[index].key);
        c_free (group->entries[index].value);
        c_free (group->entries[index].comment);
    }
    c_free (group->entries);
}

static void c_key_file_clear (CKeyFile* keyFile)
{
    size_t index;
    for (index = 0; index < keyFile->size; index++)
        c_key_group_clear (&keyFile->groups[index]);
    c_free (keyFile->groups);
    c_free (keyFile->rawData);
    keyFile->groups = NULL;
    keyFile->size = 0;
    keyFile->capacity = 0;
    keyFile->rawData = NULL;
    keyFile->rawSize = 0;
    keyFile->preserveRaw = false;
}

static int c_key_reserve_groups (CKeyFile* keyFile, size_t capacity)
{
    CKeyGroup* groups;
    if (capacity <= keyFile->capacity)
        return 0;
    groups = c_realloc_array (keyFile->groups, capacity, sizeof (*groups));
    if (groups == NULL)
        return -1;
    keyFile->groups = groups;
    keyFile->capacity = capacity;
    return 0;
}

static int c_key_reserve_entries (CKeyGroup* group, size_t capacity)
{
    CKeyEntry* entries;
    if (capacity <= group->capacity)
        return 0;
    entries = c_realloc_array (group->entries, capacity, sizeof (*entries));
    if (entries == NULL)
        return -1;
    group->entries = entries;
    group->capacity = capacity;
    return 0;
}

static char* c_key_dup (CStringView text)
{
    char* result = c_malloc (text.size + 1);
    if (result == NULL)
        return NULL;
    if (text.size != 0)
        memcpy (result, text.data, text.size);
    result[text.size] = '\0';
    return result;
}

static int c_key_comment_append (char** comment, CStringView text)
{
    size_t oldSize = *comment == NULL ? 0 : strlen (*comment);
    size_t separator = oldSize == 0 ? 0 : 1;
    char*  result;

    if (text.size > SIZE_MAX - oldSize - separator - 1) {
        errno = EOVERFLOW;
        return -1;
    }
    result = c_malloc (oldSize + separator + text.size + 1);
    if (result == NULL)
        return -1;
    if (oldSize != 0)
        memcpy (result, *comment, oldSize);
    if (separator != 0)
        result[oldSize] = '\n';
    if (text.size != 0)
        memcpy (result + oldSize + separator, text.data, text.size);
    result[oldSize + separator + text.size] = '\0';
    c_free (*comment);
    *comment = result;
    return 0;
}

static bool c_key_equal (const char* text, CStringView view)
{
    return strlen (text) == view.size && (view.size == 0 || memcmp (text, view.data, view.size) == 0);
}

static CKeyGroup* c_key_find_group (CKeyFile* keyFile, CStringView name)
{
    size_t index;
    for (index = 0; index < keyFile->size; index++)
        if (c_key_equal (keyFile->groups[index].name, name))
            return &keyFile->groups[index];
    return NULL;
}

static int c_key_add_group (CKeyFile* keyFile, CStringView name, CKeyGroup** result)
{
    CKeyGroup* group;
    size_t     capacity;
    if (keyFile->size == keyFile->capacity) {
        capacity = keyFile->capacity == 0 ? 4 : keyFile->capacity * 2;
        if (capacity < keyFile->capacity || c_key_reserve_groups (keyFile, capacity) != 0)
            return -1;
    }
    group = &keyFile->groups[keyFile->size++];
    memset (group, 0, sizeof (*group));
    group->name = c_key_dup (name);
    if (group->name == NULL) {
        keyFile->size--;
        return -1;
    }
    *result = group;
    return 0;
}

static int c_key_set (CKeyFile* keyFile, CStringView groupName, CStringView key, CStringView value)
{
    CKeyGroup* group = c_key_find_group (keyFile, groupName);
    size_t     index;
    char*      valueCopy;
    size_t     capacity;
    if (group == NULL && c_key_add_group (keyFile, groupName, &group) != 0)
        return -1;
    for (index = 0; index < group->size; index++) {
        if (c_key_equal (group->entries[index].key, key)) {
            valueCopy = c_key_dup (value);
            if (valueCopy == NULL)
                return -1;
            c_free (group->entries[index].value);
            group->entries[index].value = valueCopy;
            keyFile->preserveRaw = false;
            return 0;
        }
    }
    if (group->size == group->capacity) {
        capacity = group->capacity == 0 ? 4 : group->capacity * 2;
        if (capacity < group->capacity || c_key_reserve_entries (group, capacity) != 0)
            return -1;
    }
    group->entries[group->size].comment = NULL;
    group->entries[group->size].key = c_key_dup (key);
    group->entries[group->size].value = c_key_dup (value);
    if (group->entries[group->size].key == NULL || group->entries[group->size].value == NULL) {
        c_free (group->entries[group->size].key);
        c_free (group->entries[group->size].value);
        return -1;
    }
    group->size++;
    keyFile->preserveRaw = false;
    return 0;
}

static CStringView c_key_trim (CStringView text)
{
    while (text.size != 0 && (text.data[0] == ' ' || text.data[0] == '\t')) {
        text.data++;
        text.size--;
    }
    while (text.size != 0 && (text.data[text.size - 1] == ' ' || text.data[text.size - 1] == '\t'))
        text.size--;
    return text;
}

static int c_key_parse_line (CKeyFile* keyFile, CStringView line, CStringView* group, char** pendingComment,
                             size_t offset, size_t* errorOffset)
{
    size_t      equals;
    CStringView item;
    if (line.size == 0)
        return 0;
    if (line.data[0] == '#' || line.data[0] == ';') {
        item = c_key_trim ((CStringView){line.data + 1, line.size - 1});
        return c_key_comment_append (pendingComment, item);
    }
    item = c_key_trim (line);
    if (item.size >= 2 && item.data[0] == '[' && item.data[item.size - 1] == ']') {
        item.data++;
        item.size -= 2;
        if (item.size == 0 || memchr (item.data, ']', item.size) != NULL)
            goto parse_error;
        *group = item;
        {
            CKeyGroup* found = c_key_find_group (keyFile, item);
            if (found == NULL && c_key_add_group (keyFile, item, &found) != 0)
                return -1;
            c_free (found->comment);
            found->comment = *pendingComment;
            *pendingComment = NULL;
        }
        return 0;
    }
    if (group->data == NULL)
        goto parse_error;
    equals = 0;
    while (equals < line.size && line.data[equals] != '=')
        equals++;
    if (equals == line.size || c_key_trim ((CStringView){line.data, equals}).size == 0)
        goto parse_error;
    item = c_key_trim ((CStringView){line.data, equals});
    if (c_key_set (keyFile, *group, item, (CStringView){line.data + equals + 1, line.size - equals - 1}) != 0)
        return -1;
    if (*pendingComment != NULL) {
        CKeyGroup* found = c_key_find_group (keyFile, *group);
        CKeyEntry* entry = found == NULL ? NULL : &found->entries[found->size - 1];
        size_t     index;
        if (entry != NULL && !c_key_equal (entry->key, item)) {
            for (index = 0; index < found->size; ++index)
                if (c_key_equal (found->entries[index].key, item)) {
                    entry = &found->entries[index];
                    break;
                }
        }
        if (entry == NULL)
            return -1;
        c_free (entry->comment);
        entry->comment = *pendingComment;
        *pendingComment = NULL;
    }
    return 0;
parse_error:
    if (errorOffset != NULL)
        *errorOffset = offset;
    errno = EINVAL;
    return -1;
}

CKeyFile* c_key_file_new (void)
{
    CKeyFile* keyFile = c_calloc (1, sizeof (CKeyFile));
    if (keyFile != NULL) {
        c_atomic_ref_count_init (&keyFile->references);
        keyFile->listSeparator = ';';
    }
    return keyFile;
}

CKeyFile* c_key_file_ref (CKeyFile* keyFile)
{
    if (keyFile == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_atomic_ref_count_inc (&keyFile->references);
    return keyFile;
}

int c_key_file_set_list_separator (CKeyFile* keyFile, char separator)
{
    if (keyFile == NULL || separator == '\0' || separator == '\\') {
        errno = EINVAL;
        return -1;
    }
    keyFile->listSeparator = separator;
    keyFile->preserveRaw = false;
    return 0;
}

void c_key_file_unref (CKeyFile* keyFile)
{
    if (keyFile == NULL || !c_atomic_ref_count_dec (&keyFile->references))
        return;
    c_key_file_clear (keyFile);
    c_free (keyFile);
}

void c_key_file_free (CKeyFile* keyFile)
{
    c_key_file_unref (keyFile);
}

int c_key_file_load (CKeyFile* keyFile, CStringView data, size_t* errorOffset)
{
    CKeyFile    parsed = {0};
    CStringView group = {NULL, 0};
    size_t      lineStart = 0;
    size_t      lineEnd;
    const char* lineData;
    size_t      utf8Offset;
    char*       rawCopy = NULL;
    char*       pendingComment = NULL;
    int         result;
    parsed.listSeparator = keyFile->listSeparator == '\0' ? ';' : keyFile->listSeparator;
    if (keyFile == NULL || (data.size != 0 && data.data == NULL)) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (data, &utf8Offset) != 0) {
        if (errorOffset != NULL)
            *errorOffset = utf8Offset;
        return -1;
    }
    while (lineStart <= data.size) {
        lineEnd = lineStart;
        while (lineEnd < data.size && data.data[lineEnd] != '\n')
            lineEnd++;
        if (lineEnd > lineStart && data.data[lineEnd - 1] == '\r')
            lineEnd--;
        lineData = data.data == NULL ? "" : data.data + lineStart;
        result = c_key_parse_line (&parsed, (CStringView){lineData, lineEnd - lineStart}, &group, &pendingComment,
                                   lineStart, errorOffset);
        if (result != 0) {
            c_free (pendingComment);
            c_key_file_clear (&parsed);
            return -1;
        }
        if (lineEnd == data.size)
            break;
        lineStart = lineEnd + 1;
    }
    c_free (pendingComment);
    if (data.size != 0) {
        rawCopy = c_memdup (data.data, data.size);
        if (rawCopy == NULL) {
            c_key_file_clear (&parsed);
            errno = ENOMEM;
            return -1;
        }
    }
    c_key_file_clear (keyFile);
    parsed.references = keyFile->references;
    *keyFile = parsed;
    keyFile->rawData = rawCopy;
    keyFile->rawSize = data.size;
    keyFile->preserveRaw = true;
    if (errorOffset != NULL)
        *errorOffset = data.size;
    return 0;
}

int c_key_file_load_from_file (CKeyFile* keyFile, const char* path, size_t* errorOffset)
{
    void*  data;
    size_t size;
    int    result;

    if (keyFile == NULL || path == NULL || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_file_read_all (path, &data, &size) != 0)
        return -1;
    result = c_key_file_load (keyFile, c_string_view_from_data (data, size), errorOffset);
    c_free (data);
    return result;
}

int c_key_file_load_from_data (CKeyFile* keyFile, CStringView data, size_t* errorOffset)
{
    return c_key_file_load (keyFile, data, errorOffset);
}

int c_key_file_load_from_bytes (CKeyFile* keyFile, const CBytes* bytes, size_t* errorOffset)
{
    const void* data;
    size_t      size;

    if (keyFile == NULL || bytes == NULL) {
        errno = EINVAL;
        return -1;
    }
    data = c_bytes_data (bytes);
    size = c_bytes_size (bytes);
    return c_key_file_load (keyFile, (CStringView){(const char*)data, size}, errorOffset);
}

int c_key_file_load_from_dirs (CKeyFile* keyFile, const char* file, const char* const* directories,
                               size_t directoryCount, char** fullPath, size_t* errorOffset)
{
    char*  candidate;
    size_t index;

    if (keyFile == NULL || file == NULL || file[0] == '\0' || (directories == NULL && directoryCount != 0)) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index != directoryCount; ++index) {
        if (directories[index] == NULL)
            continue;
        candidate = c_path_join (directories[index], file);
        if (candidate == NULL)
            return -1;
        if (c_key_file_load_from_file (keyFile, candidate, errorOffset) == 0) {
            if (fullPath != NULL) {
                char* copy = c_strdup (candidate);
                if (copy == NULL) {
                    c_free (candidate);
                    return -1;
                }
                *fullPath = copy;
            }
            c_free (candidate);
            return 0;
        }
        if (errno != ENOENT) {
            c_free (candidate);
            return -1;
        }
        c_free (candidate);
    }
    errno = ENOENT;
    return -1;
}

int c_key_file_load_from_data_dirs (CKeyFile* keyFile, const char* file, char** fullPath, size_t* errorOffset)
{
    const char* dataHome;
    const char* dataDirs;
    const char* start;
    const char* end;
    char        separator;
    char*       directory;
    const char* directories[1];
    size_t      length;
    int         result;

    if (keyFile == NULL || file == NULL || file[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
    dataHome = getenv ("XDG_DATA_HOME");
    if (dataHome != NULL && dataHome[0] != '\0') {
        directories[0] = dataHome;
        result = c_key_file_load_from_dirs (keyFile, file, directories, 1, fullPath, errorOffset);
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
            directories[0] = directory;
            result = c_key_file_load_from_dirs (keyFile, file, directories, 1, fullPath, errorOffset);
            c_free (directory);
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

bool c_key_file_has_group (const CKeyFile* keyFile, CStringView group)
{
    return keyFile != NULL && c_key_find_group ((CKeyFile*)keyFile, group) != NULL;
}

bool c_key_file_has_key (const CKeyFile* keyFile, CStringView group, CStringView key)
{
    CKeyGroup* found = keyFile == NULL ? NULL : c_key_find_group ((CKeyFile*)keyFile, group);
    size_t     index;
    if (found == NULL)
        return false;
    for (index = 0; index < found->size; index++)
        if (c_key_equal (found->entries[index].key, key))
            return true;
    return false;
}

int c_key_file_remove_key (CKeyFile* keyFile, CStringView groupName, CStringView key)
{
    CKeyGroup* group;
    size_t     index;

    if (keyFile == NULL || (groupName.data == NULL && groupName.size != 0) || (key.data == NULL && key.size != 0) ||
        groupName.size == 0 || key.size == 0) {
        errno = EINVAL;
        return -1;
    }
    group = c_key_find_group (keyFile, groupName);
    if (group == NULL) {
        errno = ENOENT;
        return -1;
    }
    for (index = 0; index < group->size; index++) {
        if (c_key_equal (group->entries[index].key, key)) {
            c_free (group->entries[index].key);
            c_free (group->entries[index].value);
            if (index + 1 < group->size)
                memmove (&group->entries[index], &group->entries[index + 1],
                         (group->size - index - 1) * sizeof (*group->entries));
            --group->size;
            keyFile->preserveRaw = false;
            return 0;
        }
    }
    errno = ENOENT;
    return -1;
}

int c_key_file_remove_group (CKeyFile* keyFile, CStringView groupName)
{
    size_t index;

    if (keyFile == NULL || (groupName.data == NULL && groupName.size != 0) || groupName.size == 0) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < keyFile->size; index++) {
        if (c_key_equal (keyFile->groups[index].name, groupName)) {
            c_key_group_clear (&keyFile->groups[index]);
            if (index + 1 < keyFile->size)
                memmove (&keyFile->groups[index], &keyFile->groups[index + 1],
                         (keyFile->size - index - 1) * sizeof (*keyFile->groups));
            --keyFile->size;
            keyFile->preserveRaw = false;
            return 0;
        }
    }
    errno = ENOENT;
    return -1;
}

static int c_key_copy_names (const char* const* names, size_t count, char*** values, size_t* resultCount)
{
    char** result;
    size_t index;

    result = c_calloc_array (count + 1, sizeof (*result));
    if (result == NULL)
        return -1;
    for (index = 0; index < count; index++) {
        result[index] = c_strdup (names[index]);
        if (result[index] == NULL) {
            c_strv_free (result, index);
            return -1;
        }
    }
    *values = result;
    if (resultCount != NULL)
        *resultCount = count;
    return 0;
}

int c_key_file_get_groups (const CKeyFile* keyFile, char*** values, size_t* count)
{
    const char** names;
    size_t       index;
    int          result;

    if (keyFile == NULL || values == NULL) {
        errno = EINVAL;
        return -1;
    }
    names = c_calloc_array (keyFile->size == 0 ? 1 : keyFile->size, sizeof (*names));
    if (names == NULL)
        return -1;
    for (index = 0; index < keyFile->size; index++)
        names[index] = keyFile->groups[index].name;
    result = c_key_copy_names (names, keyFile->size, values, count);
    c_free (names);
    return result;
}

int c_key_file_get_start_group (const CKeyFile* keyFile, char** value)
{
    if (keyFile == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = NULL;
    if (keyFile->size == 0) {
        errno = ENOENT;
        return -1;
    }
    *value = c_key_dup (c_string_view_from_cstr (keyFile->groups[0].name));
    return *value == NULL ? -1 : 0;
}

int c_key_file_get_keys (const CKeyFile* keyFile, CStringView group, char*** values, size_t* count)
{
    CKeyGroup*   found;
    const char** names;
    size_t       index;
    int          result;

    if (keyFile == NULL || values == NULL) {
        errno = EINVAL;
        return -1;
    }
    found = c_key_find_group ((CKeyFile*)keyFile, group);
    if (found == NULL) {
        errno = ENOENT;
        return -1;
    }
    names = c_calloc_array (found->size == 0 ? 1 : found->size, sizeof (*names));
    if (names == NULL)
        return -1;
    for (index = 0; index < found->size; index++)
        names[index] = found->entries[index].key;
    result = c_key_copy_names (names, found->size, values, count);
    c_free (names);
    return result;
}

int c_key_file_get_string (const CKeyFile* keyFile, CStringView group, CStringView key, char** value)
{
    CKeyGroup* found = keyFile == NULL ? NULL : c_key_find_group ((CKeyFile*)keyFile, group);
    size_t     index;
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = NULL;
    if (found == NULL) {
        errno = ENOENT;
        return -1;
    }
    for (index = 0; index < found->size; index++) {
        if (c_key_equal (found->entries[index].key, key)) {
            *value = c_key_dup ((CStringView){found->entries[index].value, strlen (found->entries[index].value)});
            return *value == NULL ? -1 : 0;
        }
    }
    errno = ENOENT;
    return -1;
}

int c_key_file_get_value (const CKeyFile* keyFile, CStringView group, CStringView key, char** value)
{
    return c_key_file_get_string (keyFile, group, key, value);
}

static char* c_key_locale_name (CStringView key, CStringView locale)
{
    char*  result;
    size_t size;

    if (key.data == NULL || key.size == 0 || locale.data == NULL || locale.size == 0 ||
        memchr (locale.data, '[', locale.size) != NULL || memchr (locale.data, ']', locale.size) != NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (locale.size == 1 && locale.data[0] == 'C')
        return c_key_dup (key);
    if (key.size > SIZE_MAX - locale.size - 3) {
        errno = EOVERFLOW;
        return NULL;
    }
    size = key.size + locale.size + 2;
    result = c_malloc (size + 1);
    if (result == NULL)
        return NULL;
    memcpy (result, key.data, key.size);
    result[key.size] = '[';
    memcpy (result + key.size + 1, locale.data, locale.size);
    result[key.size + locale.size + 1] = ']';
    result[size] = '\0';
    return result;
}

int c_key_file_get_locale_string (const CKeyFile* keyFile, CStringView group, CStringView key, CStringView locale,
                                  char** value)
{
    char** variants = NULL;
    size_t variantCount = 0;
    size_t index;
    char*  localeName = NULL;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (locale.size != 0) {
        localeName = c_malloc (locale.size + 1);
        if (localeName == NULL)
            return -1;
        memcpy (localeName, locale.data, locale.size);
        localeName[locale.size] = '\0';
    }
    if (c_system_get_locale_variants (locale.size == 0 ? "C" : localeName, &variants, &variantCount) == 0) {
        for (index = 0; index != variantCount; ++index) {
            char* localeKey = c_key_locale_name (key, c_string_view_from_cstr (variants[index]));
            char* localeValue = NULL;
            int   result;
            if (localeKey == NULL) {
                c_strv_free (variants, variantCount);
                c_free (localeName);
                return -1;
            }
            result = c_key_file_get_string (keyFile, group, c_string_view_from_cstr (localeKey), &localeValue);
            c_free (localeKey);
            if (result == 0) {
                c_strv_free (variants, variantCount);
                c_free (localeName);
                *value = localeValue;
                return 0;
            }
            if (errno != ENOENT) {
                c_strv_free (variants, variantCount);
                c_free (localeName);
                return -1;
            }
        }
        c_strv_free (variants, variantCount);
    } else if (locale.size != 0) {
        char* localeKey = c_key_locale_name (key, locale);
        int   result;
        if (localeKey == NULL) {
            c_free (localeName);
            return -1;
        }
        result = c_key_file_get_string (keyFile, group, c_string_view_from_cstr (localeKey), value);
        c_free (localeKey);
        if (result == 0 || errno != ENOENT) {
            c_free (localeName);
            return result;
        }
    }
    c_free (localeName);
    return c_key_file_get_string (keyFile, group, key, value);
}

int c_key_file_get_locale_for_key (const CKeyFile* keyFile, CStringView group, CStringView key, CStringView locale,
                                   char** result)
{
    char** variants = NULL;
    size_t variantCount = 0;
    size_t index;
    char*  localeName = NULL;

    if (result == NULL || (locale.data == NULL && locale.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    *result = NULL;
    if (locale.size != 0) {
        localeName = c_malloc (locale.size + 1);
        if (localeName == NULL)
            return -1;
        memcpy (localeName, locale.data, locale.size);
        localeName[locale.size] = '\0';
    }
    if (c_system_get_locale_variants (locale.size == 0 ? "C" : localeName, &variants, &variantCount) == 0) {
        for (index = 0; index != variantCount; ++index) {
            char* localeKey = c_key_locale_name (key, c_string_view_from_cstr (variants[index]));
            bool  found;
            if (localeKey == NULL)
                break;
            found = c_key_file_has_key (keyFile, group, c_string_view_from_cstr (localeKey));
            c_free (localeKey);
            if (found) {
                *result = c_strdup (variants[index]);
                c_strv_free (variants, variantCount);
                c_free (localeName);
                return *result == NULL ? -1 : 0;
            }
        }
        c_strv_free (variants, variantCount);
    } else if (locale.size != 0) {
        char* localeKey = c_key_locale_name (key, locale);
        bool  found;
        if (localeKey == NULL) {
            c_free (localeName);
            return -1;
        }
        found = c_key_file_has_key (keyFile, group, c_string_view_from_cstr (localeKey));
        c_free (localeKey);
        if (found) {
            *result = c_strdup (localeName);
            c_free (localeName);
            return *result == NULL ? -1 : 0;
        }
    }
    c_free (localeName);
    if (c_key_file_has_key (keyFile, group, key)) {
        *result = c_strdup ("C");
        return *result == NULL ? -1 : 0;
    }
    errno = ENOENT;
    return -1;
}

int c_key_file_get_boolean (const CKeyFile* keyFile, CStringView group, CStringView key, bool* value)
{
    char* text;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string (keyFile, group, key, &text) != 0)
        return -1;
    if (strcmp (text, "true") == 0 || strcmp (text, "yes") == 0 || strcmp (text, "1") == 0) {
        *value = true;
    } else if (strcmp (text, "false") == 0 || strcmp (text, "no") == 0 || strcmp (text, "0") == 0) {
        *value = false;
    } else {
        c_free (text);
        errno = EINVAL;
        return -1;
    }
    c_free (text);
    return 0;
}

int c_key_file_get_int64 (const CKeyFile* keyFile, CStringView group, CStringView key, int64_t* value)
{
    char*   text;
    int64_t parsed;
    size_t  consumed;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string (keyFile, group, key, &text) != 0)
        return -1;
    consumed = 0;
    if (c_ascii_to_int64 (c_string_view_from_cstr (text), 10, &parsed, &consumed) != 0 || consumed != strlen (text)) {
        c_free (text);
        errno = EINVAL;
        return -1;
    }
    c_free (text);
    *value = parsed;
    return 0;
}

int c_key_file_get_int32 (const CKeyFile* keyFile, CStringView group, CStringView key, int32_t* value)
{
    int64_t parsed;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_int64 (keyFile, group, key, &parsed) != 0)
        return -1;
    if (parsed < INT32_MIN || parsed > INT32_MAX) {
        errno = ERANGE;
        return -1;
    }
    *value = (int32_t)parsed;
    return 0;
}

int c_key_file_get_integer (const CKeyFile* keyFile, CStringView group, CStringView key, int32_t* value)
{
    return c_key_file_get_int32 (keyFile, group, key, value);
}

int c_key_file_get_uint64 (const CKeyFile* keyFile, CStringView group, CStringView key, uint64_t* value)
{
    char*    text;
    uint64_t parsed;
    size_t   consumed;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string (keyFile, group, key, &text) != 0)
        return -1;
    consumed = 0;
    if (c_ascii_to_uint64 (c_string_view_from_cstr (text), 10, &parsed, &consumed) != 0 || consumed != strlen (text)) {
        c_free (text);
        errno = EINVAL;
        return -1;
    }
    c_free (text);
    *value = parsed;
    return 0;
}

int c_key_file_get_double (const CKeyFile* keyFile, CStringView group, CStringView key, double* value)
{
    char*  text;
    double parsed;
    size_t consumed;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string (keyFile, group, key, &text) != 0)
        return -1;
    consumed = 0;
    if (c_ascii_to_double (c_string_view_from_cstr (text), &parsed, &consumed) != 0 || consumed != strlen (text)) {
        c_free (text);
        errno = EINVAL;
        return -1;
    }
    c_free (text);
    *value = parsed;
    return 0;
}

static bool c_key_file_list_escape_decode (char escaped, char separator, char* output)
{
    if (escaped == separator || escaped == '\\') {
        *output = escaped;
        return true;
    }
    switch (escaped) {
    case 'n':
        *output = '\n';
        return true;
    case 't':
        *output = '\t';
        return true;
    case 'r':
        *output = '\r';
        return true;
    case 's':
        *output = ' ';
        return true;
    default:
        return false;
    }
}

static bool c_key_file_list_escape_needed (char character, char separator)
{
    return character == separator || character == '\\' || character == '\n' || character == '\t' || character == '\r' ||
           character == ' ';
}

static char c_key_file_list_escape_code (char character)
{
    switch (character) {
    case '\n':
        return 'n';
    case '\t':
        return 't';
    case '\r':
        return 'r';
    case ' ':
        return 's';
    default:
        return character;
    }
}

static int c_key_file_list_count (const char* text, char separator, size_t* count)
{
    size_t index;
    size_t result = 1;
    bool   escaped = false;

    for (index = 0; text[index] != '\0'; index++) {
        if (escaped) {
            char decoded;
            if (!c_key_file_list_escape_decode (text[index], separator, &decoded)) {
                errno = EILSEQ;
                return -1;
            }
            escaped = false;
        } else if (text[index] == '\\') {
            escaped = true;
        } else if (text[index] == separator) {
            if (result == SIZE_MAX) {
                errno = EOVERFLOW;
                return -1;
            }
            result++;
        }
    }
    if (escaped) {
        errno = EILSEQ;
        return -1;
    }
    *count = result;
    return 0;
}

int c_key_file_get_string_list (const CKeyFile* keyFile, CStringView group, CStringView key, char*** values,
                                size_t* count)
{
    char** result;
    char*  text;
    size_t fieldCount;
    size_t fieldIndex = 0;
    size_t fieldLength = 0;
    size_t index;
    bool   escaped = false;

    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string (keyFile, group, key, &text) != 0)
        return -1;
    if (c_key_file_list_count (text, keyFile->listSeparator, &fieldCount) != 0) {
        c_free (text);
        return -1;
    }
    if (fieldCount == SIZE_MAX) {
        c_free (text);
        errno = EOVERFLOW;
        return -1;
    }
    result = c_calloc_array (fieldCount + 1, sizeof (*result));
    if (result == NULL) {
        c_free (text);
        return -1;
    }
    for (index = 0;; index++) {
        char character = text[index];
        if (escaped) {
            char decoded;
            if (!c_key_file_list_escape_decode (character, keyFile->listSeparator, &decoded)) {
                c_strv_free (result, fieldIndex);
                c_free (text);
                errno = EILSEQ;
                return -1;
            }
            if (fieldLength == SIZE_MAX) {
                c_strv_free (result, fieldIndex);
                c_free (text);
                errno = EOVERFLOW;
                return -1;
            }
            escaped = false;
            fieldLength++;
        } else if (character == '\\') {
            escaped = true;
        } else if (character == keyFile->listSeparator || character == '\0') {
            if (fieldLength == SIZE_MAX) {
                c_strv_free (result, fieldIndex);
                c_free (text);
                errno = EOVERFLOW;
                return -1;
            }
            result[fieldIndex] = c_malloc (fieldLength + 1);
            if (result[fieldIndex] == NULL) {
                c_strv_free (result, fieldIndex);
                c_free (text);
                return -1;
            }
            fieldLength = 0;
            fieldIndex++;
            if (character == '\0')
                break;
        } else {
            if (fieldLength == SIZE_MAX) {
                c_strv_free (result, fieldIndex);
                c_free (text);
                errno = EOVERFLOW;
                return -1;
            }
            fieldLength++;
        }
    }
    fieldIndex = 0;
    fieldLength = 0;
    escaped = false;
    for (index = 0;; index++) {
        char character = text[index];
        if (escaped) {
            char decoded;
            if (!c_key_file_list_escape_decode (character, keyFile->listSeparator, &decoded)) {
                c_strv_free (result, fieldCount);
                c_free (text);
                errno = EILSEQ;
                return -1;
            }
            result[fieldIndex][fieldLength++] = decoded;
            escaped = false;
        } else if (character == '\\') {
            escaped = true;
        } else if (character == keyFile->listSeparator || character == '\0') {
            result[fieldIndex][fieldLength] = '\0';
            fieldIndex++;
            fieldLength = 0;
            if (character == '\0')
                break;
        } else {
            result[fieldIndex][fieldLength++] = character;
        }
    }
    c_free (text);
    *values = result;
    if (count != NULL)
        *count = fieldCount;
    return 0;
}

int c_key_file_get_locale_string_list (const CKeyFile* keyFile, CStringView group, CStringView key, CStringView locale,
                                       char*** values, size_t* count)
{
    char* localeName = NULL;
    char* localeKey = NULL;
    int   result;

    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_key_file_get_locale_for_key (keyFile, group, key, locale, &localeName);
    if (result != 0)
        return -1;
    if (localeName[0] != '\0') {
        localeKey = c_key_locale_name (key, c_string_view_from_cstr (localeName));
        if (localeKey == NULL) {
            c_free (localeName);
            return -1;
        }
    }
    result = c_key_file_get_string_list (keyFile, group, localeKey == NULL ? key : c_string_view_from_cstr (localeKey),
                                         values, count);
    c_free (localeKey);
    c_free (localeName);
    return result;
}

int c_key_file_get_boolean_list (const CKeyFile* keyFile, CStringView group, CStringView key, bool** values,
                                 size_t* count)
{
    char** strings;
    size_t stringCount;
    bool*  result;
    size_t index;

    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string_list (keyFile, group, key, &strings, &stringCount) != 0)
        return -1;
    if (stringCount == 1 && strings[0][0] == '\0') {
        result = c_malloc (sizeof (*result));
        c_strv_free (strings, stringCount);
        if (result == NULL)
            return -1;
        *values = result;
        if (count != NULL)
            *count = 0;
        return 0;
    }
    result = c_malloc_array (stringCount, sizeof (*result));
    if (result == NULL) {
        c_strv_free (strings, stringCount);
        return -1;
    }
    for (index = 0; index < stringCount; ++index) {
        if (strcmp (strings[index], "true") == 0 || strcmp (strings[index], "yes") == 0 ||
            strcmp (strings[index], "1") == 0) {
            result[index] = true;
        } else if (strcmp (strings[index], "false") == 0 || strcmp (strings[index], "no") == 0 ||
                   strcmp (strings[index], "0") == 0) {
            result[index] = false;
        } else {
            c_free (result);
            c_strv_free (strings, stringCount);
            errno = EINVAL;
            return -1;
        }
    }
    c_strv_free (strings, stringCount);
    *values = result;
    if (count != NULL)
        *count = stringCount;
    return 0;
}

int c_key_file_get_double_list (const CKeyFile* keyFile, CStringView group, CStringView key, double** values,
                                size_t* count)
{
    char**  strings;
    size_t  stringCount;
    double* result;
    size_t  index;

    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string_list (keyFile, group, key, &strings, &stringCount) != 0)
        return -1;
    if (stringCount == 1 && strings[0][0] == '\0') {
        result = c_malloc (sizeof (*result));
        c_strv_free (strings, stringCount);
        if (result == NULL)
            return -1;
        *values = result;
        if (count != NULL)
            *count = 0;
        return 0;
    }
    result = c_malloc_array (stringCount, sizeof (*result));
    if (result == NULL) {
        c_strv_free (strings, stringCount);
        return -1;
    }
    for (index = 0; index < stringCount; ++index) {
        size_t consumed = 0;
        if (c_ascii_to_double (c_string_view_from_cstr (strings[index]), &result[index], &consumed) != 0 ||
            consumed != strlen (strings[index])) {
            c_free (result);
            c_strv_free (strings, stringCount);
            errno = EINVAL;
            return -1;
        }
    }
    c_strv_free (strings, stringCount);
    *values = result;
    if (count != NULL)
        *count = stringCount;
    return 0;
}

int c_key_file_get_int64_list (const CKeyFile* keyFile, CStringView group, CStringView key, int64_t** values,
                               size_t* count)
{
    char**   strings;
    size_t   stringCount;
    int64_t* result;
    size_t   index;

    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string_list (keyFile, group, key, &strings, &stringCount) != 0)
        return -1;
    if (stringCount == 1 && strings[0][0] == '\0') {
        result = c_malloc (sizeof (*result));
        c_strv_free (strings, stringCount);
        if (result == NULL)
            return -1;
        *values = result;
        if (count != NULL)
            *count = 0;
        return 0;
    }
    result = c_malloc_array (stringCount, sizeof (*result));
    if (result == NULL) {
        c_strv_free (strings, stringCount);
        return -1;
    }
    for (index = 0; index < stringCount; ++index) {
        size_t consumed;
        if (c_ascii_to_int64 (c_string_view_from_cstr (strings[index]), 10, &result[index], &consumed) != 0 ||
            consumed != strlen (strings[index])) {
            c_free (result);
            c_strv_free (strings, stringCount);
            errno = EINVAL;
            return -1;
        }
    }
    c_strv_free (strings, stringCount);
    *values = result;
    if (count != NULL)
        *count = stringCount;
    return 0;
}

int c_key_file_get_int32_list (const CKeyFile* keyFile, CStringView group, CStringView key, int32_t** values,
                               size_t* count)
{
    int64_t* wideValues;
    size_t   valueCount;
    int32_t* result;
    size_t   index;

    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_int64_list (keyFile, group, key, &wideValues, &valueCount) != 0)
        return -1;
    result = c_malloc_array (valueCount, sizeof (*result));
    if (result == NULL) {
        c_free (wideValues);
        return -1;
    }
    for (index = 0; index < valueCount; ++index) {
        if (wideValues[index] < INT32_MIN || wideValues[index] > INT32_MAX) {
            c_free (result);
            c_free (wideValues);
            errno = ERANGE;
            return -1;
        }
        result[index] = (int32_t)wideValues[index];
    }
    c_free (wideValues);
    *values = result;
    if (count != NULL)
        *count = valueCount;
    return 0;
}

int c_key_file_get_integer_list (const CKeyFile* keyFile, CStringView group, CStringView key, int32_t** values,
                                 size_t* count)
{
    return c_key_file_get_int32_list (keyFile, group, key, values, count);
}

int c_key_file_get_uint64_list (const CKeyFile* keyFile, CStringView group, CStringView key, uint64_t** values,
                                size_t* count)
{
    char**    strings;
    size_t    stringCount;
    uint64_t* result;
    size_t    index;

    if (values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_get_string_list (keyFile, group, key, &strings, &stringCount) != 0)
        return -1;
    if (stringCount == 1 && strings[0][0] == '\0') {
        result = c_malloc (sizeof (*result));
        c_strv_free (strings, stringCount);
        if (result == NULL)
            return -1;
        *values = result;
        if (count != NULL)
            *count = 0;
        return 0;
    }
    result = c_malloc_array (stringCount, sizeof (*result));
    if (result == NULL) {
        c_strv_free (strings, stringCount);
        return -1;
    }
    for (index = 0; index < stringCount; ++index) {
        size_t consumed = 0;
        if (c_ascii_to_uint64 (c_string_view_from_cstr (strings[index]), 10, &result[index], &consumed) != 0 ||
            consumed != strlen (strings[index])) {
            c_free (result);
            c_strv_free (strings, stringCount);
            errno = EINVAL;
            return -1;
        }
    }
    c_strv_free (strings, stringCount);
    *values = result;
    if (count != NULL)
        *count = stringCount;
    return 0;
}

int c_key_file_set_string (CKeyFile* keyFile, CStringView group, CStringView key, CStringView value)
{
    if (keyFile == NULL || group.size == 0 || group.data == NULL || key.size == 0 || key.data == NULL ||
        (value.size != 0 && value.data == NULL)) {
        errno = EINVAL;
        return -1;
    }
    if (!c_utf8_validate (group) || !c_utf8_validate (key) || !c_utf8_validate (value)) {
        errno = EILSEQ;
        return -1;
    }
    return c_key_set (keyFile, group, key, value);
}

int c_key_file_set_value (CKeyFile* keyFile, CStringView group, CStringView key, CStringView value)
{
    return c_key_file_set_string (keyFile, group, key, value);
}

int c_key_file_set_locale_string (CKeyFile* keyFile, CStringView group, CStringView key, CStringView locale,
                                  CStringView value)
{
    char* localeKey;
    int   result;

    localeKey = c_key_locale_name (key, locale);
    if (localeKey == NULL)
        return -1;
    result = c_key_file_set_string (keyFile, group, c_string_view_from_cstr (localeKey), value);
    c_free (localeKey);
    return result;
}

int c_key_file_set_boolean (CKeyFile* keyFile, CStringView group, CStringView key, bool value)
{
    return c_key_file_set_string (keyFile, group, key, c_string_view_from_cstr (value ? "true" : "false"));
}

int c_key_file_set_int64 (CKeyFile* keyFile, CStringView group, CStringView key, int64_t value)
{
    char   buffer[32];
    size_t required;

    if (c_ascii_from_int64 (value, 10, buffer, sizeof (buffer), &required) != 0)
        return -1;
    return c_key_file_set_string (keyFile, group, key, (CStringView){buffer, required});
}

int c_key_file_set_int32 (CKeyFile* keyFile, CStringView group, CStringView key, int32_t value)
{
    return c_key_file_set_int64 (keyFile, group, key, value);
}

int c_key_file_set_integer (CKeyFile* keyFile, CStringView group, CStringView key, int32_t value)
{
    return c_key_file_set_int32 (keyFile, group, key, value);
}

int c_key_file_set_uint64 (CKeyFile* keyFile, CStringView group, CStringView key, uint64_t value)
{
    char   buffer[32];
    size_t required;

    if (c_ascii_from_uint64 (value, 10, buffer, sizeof (buffer), &required) != 0)
        return -1;
    return c_key_file_set_string (keyFile, group, key, (CStringView){buffer, required});
}

int c_key_file_set_double (CKeyFile* keyFile, CStringView group, CStringView key, double value)
{
    char   buffer[128];
    size_t required;

    if (c_ascii_from_double (value, buffer, sizeof (buffer), &required) != 0)
        return -1;
    return c_key_file_set_string (keyFile, group, key, (CStringView){buffer, required});
}

int c_key_file_set_string_list (CKeyFile* keyFile, CStringView group, CStringView key, const char* const* values,
                                size_t count)
{
    char*  text;
    size_t length = 0;
    size_t index;
    size_t offset = 0;
    int    result;

    if (count != 0 && values == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < count; index++) {
        size_t characterIndex;
        if (values[index] == NULL) {
            errno = EINVAL;
            return -1;
        }
        if (index != 0 && length == SIZE_MAX) {
            errno = EOVERFLOW;
            return -1;
        }
        if (index != 0)
            length++;
        for (characterIndex = 0; values[index][characterIndex] != '\0'; characterIndex++) {
            if (length == SIZE_MAX) {
                errno = EOVERFLOW;
                return -1;
            }
            length += c_key_file_list_escape_needed (values[index][characterIndex], keyFile->listSeparator) ? 2 : 1;
        }
    }
    if (length == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    text = c_malloc (length + 1);
    if (text == NULL)
        return -1;
    for (index = 0; index < count; index++) {
        size_t characterIndex;
        if (index != 0)
            text[offset++] = keyFile->listSeparator;
        for (characterIndex = 0; values[index][characterIndex] != '\0'; characterIndex++) {
            if (c_key_file_list_escape_needed (values[index][characterIndex], keyFile->listSeparator))
                text[offset++] = '\\';
            text[offset++] = c_key_file_list_escape_code (values[index][characterIndex]);
        }
    }
    text[offset] = '\0';
    result = c_key_file_set_string (keyFile, group, key, (CStringView){text, length});
    c_free (text);
    return result;
}

int c_key_file_set_locale_string_list (CKeyFile* keyFile, CStringView group, CStringView key, CStringView locale,
                                       const char* const* values, size_t count)
{
    char* localeKey;
    int   result;

    localeKey = c_key_locale_name (key, locale);
    if (localeKey == NULL)
        return -1;
    result = c_key_file_set_string_list (keyFile, group, c_string_view_from_cstr (localeKey), values, count);
    c_free (localeKey);
    return result;
}

int c_key_file_set_boolean_list (CKeyFile* keyFile, CStringView group, CStringView key, const bool* values,
                                 size_t count)
{
    CString* output;
    size_t   index;

    if (count != 0 && values == NULL) {
        errno = EINVAL;
        return -1;
    }
    output = c_string_new (NULL);
    if (output == NULL)
        return -1;
    for (index = 0; index < count; ++index) {
        const char* text = values[index] ? "true" : "false";
        if ((index != 0 && c_string_append_char (output, keyFile->listSeparator) != 0) ||
            c_string_append_length (output, text, strlen (text)) != 0) {
            c_string_free (output);
            return -1;
        }
    }
    {
        char*  data;
        size_t size;
        int    result = c_string_free_to_data (output, &data, &size);
        if (result != 0)
            return -1;
        result = c_key_file_set_string (keyFile, group, key, (CStringView){data, size});
        c_free (data);
        return result;
    }
}

int c_key_file_set_double_list (CKeyFile* keyFile, CStringView group, CStringView key, const double* values,
                                size_t count)
{
    CString* output;
    size_t   index;

    if (count != 0 && values == NULL) {
        errno = EINVAL;
        return -1;
    }
    output = c_string_new (NULL);
    if (output == NULL)
        return -1;
    for (index = 0; index < count; ++index) {
        char   buffer[128];
        size_t required;
        if ((index != 0 && c_string_append_char (output, keyFile->listSeparator) != 0) ||
            c_ascii_from_double (values[index], buffer, sizeof (buffer), &required) != 0 ||
            c_string_append_length (output, buffer, required) != 0) {
            c_string_free (output);
            return -1;
        }
    }
    {
        char*  data;
        size_t size;
        int    result = c_string_free_to_data (output, &data, &size);
        if (result != 0)
            return -1;
        result = c_key_file_set_string (keyFile, group, key, (CStringView){data, size});
        c_free (data);
        return result;
    }
}

int c_key_file_set_int64_list (CKeyFile* keyFile, CStringView group, CStringView key, const int64_t* values,
                               size_t count)
{
    CString* output;
    size_t   index;

    if (count != 0 && values == NULL) {
        errno = EINVAL;
        return -1;
    }
    output = c_string_new (NULL);
    if (output == NULL)
        return -1;
    for (index = 0; index < count; ++index) {
        char   buffer[32];
        size_t required;
        if ((index != 0 && c_string_append_char (output, keyFile->listSeparator) != 0) ||
            c_ascii_from_int64 (values[index], 10, buffer, sizeof (buffer), &required) != 0 ||
            c_string_append_length (output, buffer, required) != 0) {
            c_string_free (output);
            return -1;
        }
    }
    {
        char*  data;
        size_t size;
        int    result = c_string_free_to_data (output, &data, &size);
        if (result != 0)
            return -1;
        result = c_key_file_set_string (keyFile, group, key, (CStringView){data, size});
        c_free (data);
        return result;
    }
}

int c_key_file_set_int32_list (CKeyFile* keyFile, CStringView group, CStringView key, const int32_t* values,
                               size_t count)
{
    CString* output;
    size_t   index;

    if (count != 0 && values == NULL) {
        errno = EINVAL;
        return -1;
    }
    output = c_string_new (NULL);
    if (output == NULL)
        return -1;
    for (index = 0; index < count; ++index) {
        char   buffer[32];
        size_t required;
        if ((index != 0 && c_string_append_char (output, keyFile->listSeparator) != 0) ||
            c_ascii_from_int64 (values[index], 10, buffer, sizeof (buffer), &required) != 0 ||
            c_string_append_length (output, buffer, required) != 0) {
            c_string_free (output);
            return -1;
        }
    }
    {
        char*  data;
        size_t size;
        int    result = c_string_free_to_data (output, &data, &size);
        if (result != 0)
            return -1;
        result = c_key_file_set_string (keyFile, group, key, (CStringView){data, size});
        c_free (data);
        return result;
    }
}

int c_key_file_set_uint64_list (CKeyFile* keyFile, CStringView group, CStringView key, const uint64_t* values,
                                size_t count)
{
    CString* output;
    size_t   index;

    if (count != 0 && values == NULL) {
        errno = EINVAL;
        return -1;
    }
    output = c_string_new (NULL);
    if (output == NULL)
        return -1;
    for (index = 0; index < count; ++index) {
        char   buffer[32];
        size_t required;
        if ((index != 0 && c_string_append_char (output, keyFile->listSeparator) != 0) ||
            c_ascii_from_uint64 (values[index], 10, buffer, sizeof (buffer), &required) != 0 ||
            c_string_append_length (output, buffer, required) != 0) {
            c_string_free (output);
            return -1;
        }
    }
    {
        char*  data;
        size_t size;
        int    result = c_string_free_to_data (output, &data, &size);
        if (result != 0)
            return -1;
        result = c_key_file_set_string (keyFile, group, key, (CStringView){data, size});
        c_free (data);
        return result;
    }
}

int c_key_file_set_comment (CKeyFile* keyFile, CStringView groupName, CStringView key, CStringView comment)
{
    CKeyGroup* group;
    CKeyEntry* entry = NULL;
    size_t     index;
    char*      copy;

    if (keyFile == NULL || groupName.size == 0 || (groupName.data == NULL && groupName.size != 0) ||
        (key.data == NULL && key.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (comment.data == NULL && comment.size == 0)
        return c_key_file_remove_comment (keyFile, groupName, key);
    if (!c_utf8_validate (comment)) {
        errno = EINVAL;
        return -1;
    }
    group = c_key_find_group (keyFile, groupName);
    if (group == NULL) {
        errno = ENOENT;
        return -1;
    }
    if (key.size != 0) {
        for (index = 0; index < group->size; ++index)
            if (c_key_equal (group->entries[index].key, key)) {
                entry = &group->entries[index];
                break;
            }
        if (entry == NULL) {
            errno = ENOENT;
            return -1;
        }
    }
    copy = c_key_dup (comment);
    if (copy == NULL)
        return -1;
    if (entry == NULL) {
        c_free (group->comment);
        group->comment = copy;
    } else {
        c_free (entry->comment);
        entry->comment = copy;
    }
    keyFile->preserveRaw = false;
    return 0;
}

int c_key_file_get_comment (const CKeyFile* keyFile, CStringView groupName, CStringView key, char** comment)
{
    CKeyGroup*  group;
    CKeyEntry*  entry = NULL;
    size_t      index;
    const char* value;

    if (comment == NULL) {
        errno = EINVAL;
        return -1;
    }
    *comment = NULL;
    if (keyFile == NULL || groupName.size == 0 || (groupName.data == NULL && groupName.size != 0) ||
        (key.data == NULL && key.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    group = c_key_find_group ((CKeyFile*)keyFile, groupName);
    if (group == NULL) {
        errno = ENOENT;
        return -1;
    }
    if (key.size != 0) {
        for (index = 0; index < group->size; ++index)
            if (c_key_equal (group->entries[index].key, key)) {
                entry = &group->entries[index];
                break;
            }
        if (entry == NULL) {
            errno = ENOENT;
            return -1;
        }
    }
    value = entry == NULL ? group->comment : entry->comment;
    if (value == NULL) {
        errno = ENOENT;
        return -1;
    }
    *comment = c_strdup (value);
    return *comment == NULL ? -1 : 0;
}

int c_key_file_remove_comment (CKeyFile* keyFile, CStringView groupName, CStringView key)
{
    CKeyGroup* group;
    CKeyEntry* entry = NULL;
    size_t     index;
    char**     value;

    if (keyFile == NULL || groupName.size == 0 || (groupName.data == NULL && groupName.size != 0) ||
        (key.data == NULL && key.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    group = c_key_find_group (keyFile, groupName);
    if (group == NULL) {
        errno = ENOENT;
        return -1;
    }
    if (key.size != 0) {
        for (index = 0; index < group->size; ++index)
            if (c_key_equal (group->entries[index].key, key)) {
                entry = &group->entries[index];
                break;
            }
        if (entry == NULL) {
            errno = ENOENT;
            return -1;
        }
    }
    value = entry == NULL ? &group->comment : &entry->comment;
    if (*value == NULL) {
        errno = ENOENT;
        return -1;
    }
    c_free (*value);
    *value = NULL;
    keyFile->preserveRaw = false;
    return 0;
}

static int c_key_append_comment (CString* output, const char* comment)
{
    const char* line = comment;

    if (comment == NULL)
        return 0;
    for (;;) {
        const char* end = strchr (line, '\n');
        size_t      length = end == NULL ? strlen (line) : (size_t)(end - line);
        if (c_string_append (output, "# ") != 0 || c_string_append_length (output, line, length) != 0 ||
            c_string_append_char (output, '\n') != 0)
            return -1;
        if (end == NULL)
            return 0;
        line = end + 1;
    }
}

int c_key_file_to_data (const CKeyFile* keyFile, char** data, size_t* size)
{
    CString* output;
    size_t   groupIndex;
    size_t   entryIndex;
    if (keyFile == NULL || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    *data = NULL;
    *size = 0;
    if (keyFile->preserveRaw) {
        *data = c_malloc (keyFile->rawSize + 1);
        if (*data == NULL)
            return -1;
        if (keyFile->rawSize != 0)
            memcpy (*data, keyFile->rawData, keyFile->rawSize);
        (*data)[keyFile->rawSize] = '\0';
        *size = keyFile->rawSize;
        return 0;
    }
    output = c_string_new (NULL);
    if (output == NULL)
        return -1;
    for (groupIndex = 0; groupIndex < keyFile->size; groupIndex++) {
        if (c_key_append_comment (output, keyFile->groups[groupIndex].comment) != 0 ||
            c_string_append_char (output, '[') != 0 ||
            c_string_append (output, keyFile->groups[groupIndex].name) != 0 || c_string_append (output, "]\n") != 0)
            goto fail;
        for (entryIndex = 0; entryIndex < keyFile->groups[groupIndex].size; entryIndex++) {
            if (c_key_append_comment (output, keyFile->groups[groupIndex].entries[entryIndex].comment) != 0 ||
                c_string_append (output, keyFile->groups[groupIndex].entries[entryIndex].key) != 0 ||
                c_string_append_char (output, '=') != 0 ||
                c_string_append (output, keyFile->groups[groupIndex].entries[entryIndex].value) != 0 ||
                c_string_append_char (output, '\n') != 0)
                goto fail;
        }
    }
    return c_string_free_to_data (output, data, size);
fail:
    c_string_free (output);
    return -1;
}

int c_key_file_save_to_file (const CKeyFile* keyFile, const char* path)
{
    char*  data;
    size_t size;
    int    result;

    if (keyFile == NULL || path == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_key_file_to_data (keyFile, &data, &size) != 0)
        return -1;
    result = c_file_write_all_atomic (path, data, size);
    c_free (data);
    return result;
}

int c_key_file_set_integer_list (CKeyFile* keyFile, CStringView group, CStringView key, const int32_t* values,
                                 size_t count)
{
    return c_key_file_set_int32_list (keyFile, group, key, values, count);
}
