#include <clib/backtrace.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    void*  frames[32];
    size_t count;

    assert (c_backtrace_capture (NULL, 0, &count) == 0 && count == 0);
    assert (c_backtrace_capture (frames, 32, &count) == 0 && count != 0 && count <= 32);
    errno = 0;
    assert (c_backtrace_capture (NULL, 1, &count) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_backtrace_capture (frames, 1, NULL) == -1 && errno == EINVAL);
    return 0;
}
