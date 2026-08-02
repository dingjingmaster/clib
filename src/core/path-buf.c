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

const char* c_path_buf_get (const CPathBuf* path)
{
    return path == NULL ? NULL : path->data;
}

size_t c_path_buf_size (const CPathBuf* path)
{
    return path == NULL ? 0 : path->size;
}
