#include <clib/memory.h>
#include <clib/path.h>

#include <errno.h>
#include <string.h>

int main (void)
{
    char* path;

#if defined(_WIN32)
    if (!c_path_is_absolute ("C:\\tmp\\file") || c_path_is_absolute ("tmp\\file") || c_path_is_absolute (NULL)) {
#else
    if (!c_path_is_absolute ("/tmp/file") || c_path_is_absolute ("tmp/file") || c_path_is_absolute (NULL)) {
#endif
        return 1;
    }
    errno = 0;
    if (c_path_join (NULL, "file") != NULL || errno != EINVAL) {
        return 2;
    }
    path = c_path_join ("/tmp", "file");
    if (path == NULL
#if defined(_WIN32)
        || strcmp (path, "/tmp\\file") != 0
#else
        || strcmp (path, "/tmp/file") != 0
#endif
    ) {
        c_free (path);
        return 3;
    }
    c_free (path);
    path = c_path_join ("/tmp/", "/file");
    if (path == NULL || strcmp (path, "/tmp/file") != 0) {
        c_free (path);
        return 4;
    }
    c_free (path);
    path = c_path_join ("", "file");
    if (path == NULL || strcmp (path, "file") != 0) {
        c_free (path);
        return 5;
    }
    c_free (path);
    return 0;
}
