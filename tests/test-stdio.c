#include <clib/stdio.h>

#include <assert.h>
#include <fcntl.h>
#include <string.h>
#if !defined(_WIN32)
#include <unistd.h>
#endif

int main (void)
{
    const char*    path = "clib-test-stdio.txt";
    CStdioFileInfo info;
    int            fd;
    FILE*          file = c_stdio_fopen (path, "wb");
    assert (file != NULL);
    assert (fwrite ("stdio", 1, 5, file) == 5 && fclose (file) == 0);
    assert (c_stdio_stat (path, &info) == 0 && info.regular && info.size == 5);
    assert (c_stdio_rename (path, "clib-test-stdio-renamed.txt") == 0);
    assert (c_stdio_remove ("clib-test-stdio-renamed.txt") == 0);
    fd = c_open (path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    assert (fd >= 0);
    assert (c_close (fd) == 0);
    assert (c_stat (path, &info) == 0 && info.regular);
    assert (c_chmod (path, 0600) == 0);
    assert (c_rename (path, "clib-test-stdio-renamed.txt") == 0);
    assert (c_unlink ("clib-test-stdio-renamed.txt") == 0);
    assert (c_mkdir ("clib-test-stdio-dir", 0700) == 0);
    assert (c_rmdir ("clib-test-stdio-dir") == 0);
    return 0;
}
