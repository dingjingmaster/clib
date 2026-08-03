#include <clib/path-buf.h>

#include <assert.h>
#include <string.h>

int main (void)
{
    CPathBuf* path = c_path_buf_new ("root");
    assert (path != NULL);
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
