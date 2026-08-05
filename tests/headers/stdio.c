#include <clib/stdio.h>

int main (void)
{
    CStdioFileInfo info = {0};
    return c_stdio_stat ("", &info) == 0;
}
