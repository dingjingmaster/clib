#include <clib/memory.h>
#include <clib/path.h>

#include <errno.h>
#include <string.h>

int main (void)
{
    char* path;
    const char* parts[] = {"alpha", "beta", "gamma", NULL};
    const char* suffix;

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
#if defined(_WIN32)
    suffix = c_path_skip_root ("C:\\tmp\\file");
    if (suffix == NULL || strcmp (suffix, "tmp\\file") != 0 || c_path_skip_root ("relative\\file") != NULL) {
#else
    suffix = c_path_skip_root ("/tmp/file");
    if (suffix == NULL || strcmp (suffix, "tmp/file") != 0 || c_path_skip_root ("relative/file") != NULL) {
#endif
        return 20;
    }
    if (c_path_skip_root (NULL) != NULL) {
        return 21;
    }
    errno = 0;
    if (c_path_basename (NULL) != NULL || errno != EINVAL) {
        return 10;
    }
    errno = 0;
    if (c_path_dirname (NULL) != NULL || errno != EINVAL) {
        return 11;
    }
    path = c_path_basename ("");
    if (path == NULL || strcmp (path, ".") != 0) {
        c_free (path);
        return 12;
    }
    c_free (path);
    path = c_path_dirname ("");
    if (path == NULL || strcmp (path, ".") != 0) {
        c_free (path);
        return 13;
    }
    c_free (path);
    path = c_path_basename ("/");
    if (path == NULL || strcmp (path, "/") != 0) {
        c_free (path);
        return 14;
    }
    c_free (path);
    path = c_path_dirname ("/");
    if (path == NULL || strcmp (path, "/") != 0) {
        c_free (path);
        return 15;
    }
    c_free (path);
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
    path = c_path_basename ("/tmp/file.txt");
    if (path == NULL || strcmp (path, "file.txt") != 0) {
        c_free (path);
        return 6;
    }
    c_free (path);
    path = c_path_dirname ("/tmp/file.txt");
    if (path == NULL || strcmp (path, "/tmp") != 0) {
        c_free (path);
        return 7;
    }
    c_free (path);
    path = c_path_basename ("foo/");
    if (path == NULL || strcmp (path, "foo") != 0) {
        c_free (path);
        return 8;
    }
    c_free (path);
    path = c_path_dirname ("foo/");
    if (path == NULL || strcmp (path, ".") != 0) {
        c_free (path);
        return 9;
    }
    c_free (path);
    path = c_build_pathv (":", parts);
    if (path == NULL || strcmp (path, "alpha:beta:gamma") != 0) {
        c_free (path);
        return 16;
    }
    c_free (path);
    path = c_build_filenamev (parts);
    if (path == NULL
#if defined(_WIN32)
        || strcmp (path, "alpha\\beta\\gamma") != 0
#else
        || strcmp (path, "alpha/beta/gamma") != 0
#endif
    ) {
        c_free (path);
        return 17;
    }
    c_free (path);
    path = c_path_canonicalize ("../leaf", "/tmp/root/child");
    if (path == NULL || strcmp (path, "/tmp/root/leaf") != 0) {
        c_free (path);
        return 18;
    }
    c_free (path);
    errno = 0;
    if (c_path_canonicalize (NULL, "/tmp") != NULL || errno != EINVAL) {
        return 19;
    }
    return 0;
}
