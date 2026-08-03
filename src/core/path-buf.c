#include "path-buf.h"

#include "path.h"

#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <string.h>

struct _CPathBuf
{
    char*  data;
    size_t size;
};

CPathBuf* c_path_buf_new (const char* path)
{
    CPathBuf* result;

    if (path == NULL) {
        errno = EINVAL;
        return NULL;
    }
    result = (CPathBuf*)c_calloc (1, sizeof (*result));
    if (result == NULL)
        return NULL;
    result->data = c_strdup (path);
    if (result->data == NULL) {
        c_free (result);
        return NULL;
    }
    result->size = strlen (path);
    return result;
}

void c_path_buf_free (CPathBuf* path)
{
    if (path != NULL) {
        c_free (path->data);
        c_free (path);
    }
}

int c_path_buf_push (CPathBuf* path, const char* part)
{
    char* joined;

    if (path == NULL || part == NULL) {
        errno = EINVAL;
        return -1;
    }
    joined = c_path_join (path->data, part);
    if (joined == NULL)
        return -1;
    c_free (path->data);
    path->data = joined;
    path->size = strlen (joined);
    return 0;
}

int c_path_buf_pop (CPathBuf* path)
{
    size_t index;

    if (path == NULL || path->data == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (path->size == 0)
        return 0;
    index = path->size;
    while (index > 0 && path->data[index - 1] != '/' && path->data[index - 1] != '\\')
        --index;
    while (index > 1 && (path->data[index - 1] == '/' || path->data[index - 1] == '\\'))
        --index;
    path->data[index] = '\0';
    path->size = index;
    return 0;
}

int c_path_buf_normalize (CPathBuf* path)
{
    const char* input;
    char*       normalized;
    size_t      length;
    size_t      index;
    size_t      outputSize;
    size_t      rootSize = 0;
    char        separator = '/';

    if (path == NULL || path->data == NULL) {
        errno = EINVAL;
        return -1;
    }
    input = path->data;
    length = path->size;
#if defined(_WIN32)
    separator = '\\';
#endif
    normalized = (char*)c_malloc (length + 2);
    if (normalized == NULL)
        return -1;
    index = 0;
#if defined(_WIN32)
    if (length >= 3 && ((input[0] >= 'A' && input[0] <= 'Z') || (input[0] >= 'a' && input[0] <= 'z')) &&
        input[1] == ':' && (input[2] == '/' || input[2] == '\\')) {
        normalized[0] = input[0];
        normalized[1] = ':';
        normalized[2] = separator;
        rootSize = 3;
        index = 3;
        while (index < length && (input[index] == '/' || input[index] == '\\'))
            ++index;
    }
#else
    if (length != 0 && input[0] == '/') {
        normalized[0] = separator;
        rootSize = 1;
        index = 1;
        while (index < length && input[index] == '/')
            ++index;
    }
#endif
    outputSize = rootSize;
    while (index < length) {
        size_t start;
        size_t tokenSize;

        while (index < length && (input[index] == '/' || input[index] == '\\'))
            ++index;
        if (index == length)
            break;
        start = index;
        while (index < length && input[index] != '/' && input[index] != '\\')
            ++index;
        tokenSize = index - start;
        if (tokenSize == 1 && input[start] == '.')
            continue;
        if (tokenSize == 2 && input[start] == '.' && input[start + 1] == '.') {
            if (outputSize > rootSize) {
                size_t cursor = outputSize;

                while (cursor > rootSize && normalized[cursor - 1] != separator)
                    --cursor;
                if (outputSize - cursor == 2 && normalized[cursor] == '.' && normalized[cursor + 1] == '.') {
                    normalized[outputSize++] = separator;
                    normalized[outputSize++] = '.';
                    normalized[outputSize++] = '.';
                } else if (cursor > rootSize) {
                    outputSize = cursor - 1;
                } else {
                    outputSize = rootSize;
                }
                continue;
            }
            if (rootSize != 0)
                continue;
            if (outputSize != 0 && normalized[outputSize - 1] != separator)
                normalized[outputSize++] = separator;
            memcpy (normalized + outputSize, input + start, tokenSize);
            outputSize += tokenSize;
            continue;
        }
        if (outputSize > rootSize && normalized[outputSize - 1] != separator)
            normalized[outputSize++] = separator;
        memcpy (normalized + outputSize, input + start, tokenSize);
        outputSize += tokenSize;
    }
    if (outputSize == 0)
        normalized[outputSize++] = '.';
    normalized[outputSize] = '\0';
    c_free (path->data);
    path->data = normalized;
    path->size = outputSize;
    return 0;
}

const char* c_path_buf_get (const CPathBuf* path)
{
    return path == NULL ? NULL : path->data;
}

size_t c_path_buf_size (const CPathBuf* path)
{
    return path == NULL ? 0 : path->size;
}
