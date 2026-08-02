#include <clib/path-buf.h>

int main (void)
{
    CPathBuf* path = c_path_buf_new ("root");
    int       result = path == NULL;
    c_path_buf_free (path);
    return result;
}
