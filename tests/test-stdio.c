#include <clib/stdio.h>

#include <assert.h>
#include <string.h>

int main (void)
{
    const char*    path = "clib-test-stdio.txt";
    CStdioFileInfo info;
    FILE*          file = c_stdio_fopen (path, "wb");
    assert (file != NULL);
    assert (fwrite ("stdio", 1, 5, file) == 5 && fclose (file) == 0);
    assert (c_stdio_stat (path, &info) == 0 && info.regular && info.size == 5);
    assert (c_stdio_rename (path, "clib-test-stdio-renamed.txt") == 0);
    assert (c_stdio_remove ("clib-test-stdio-renamed.txt") == 0);
    return 0;
}
