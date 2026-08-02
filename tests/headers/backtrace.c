#include <clib/backtrace.h>

int main (void)
{
    void*  frame;
    size_t count;
    return c_backtrace_capture (&frame, 1, &count);
}
