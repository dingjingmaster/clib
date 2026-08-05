#include <clib/path-buf.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

int main (void)
{
    CPathBuf* path;
    errno = 0;
    path = c_path_buf_new (NULL);
    assert (path == NULL && errno == EINVAL);
    errno = 0;
    assert (c_path_buf_push (NULL, "child") == -1 && errno == EINVAL);
    errno = 0;
    assert (c_path_buf_pop (NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_path_buf_normalize (NULL) == -1 && errno == EINVAL);

    path = c_path_buf_new ("root");
    assert (path != NULL);
    errno = 0;
    assert (c_path_buf_push (path, NULL) == -1 && errno == EINVAL);
    assert (strcmp (c_path_buf_get (path), "root") == 0 && c_path_buf_size (path) == 4);
    assert (c_path_buf_push (path, "child") == 0);
    assert (strcmp (c_path_buf_get (path), "root/child") == 0);
    assert (c_path_buf_pop (path) == 0);
    assert (strcmp (c_path_buf_get (path), "root") == 0);
    assert (c_path_buf_push (path, "./child/../leaf") == 0);
    assert (c_path_buf_normalize (path) == 0);
    assert (strcmp (c_path_buf_get (path), "root/leaf") == 0);
    c_path_buf_free (path);

    path = c_path_buf_new (".././a/../../b//");
    assert (path != NULL);
    assert (c_path_buf_normalize (path) == 0);
    assert (strcmp (c_path_buf_get (path), "../../b") == 0);
    c_path_buf_free (path);

    path = c_path_buf_new ("/a/../b//./");
    assert (path != NULL);
    assert (c_path_buf_normalize (path) == 0);
    assert (strcmp (c_path_buf_get (path), "/b") == 0);
    c_path_buf_free (path);
    return 0;
}
