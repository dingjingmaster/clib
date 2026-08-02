#include <clib/wakeup.h>

#include <errno.h>

int main (void)
{
    CWakeup wakeup;

    wakeup.impl = NULL;
    if (c_wakeup_init (&wakeup) != 0 || c_wakeup_handle (&wakeup) == (intptr_t)-1 || c_wakeup_consume (&wakeup) != 0 ||
        c_wakeup_signal (&wakeup) != 0 || c_wakeup_signal (&wakeup) != 0 || c_wakeup_consume (&wakeup) != 0) {
        c_wakeup_clear (&wakeup);
        return 1;
    }
    c_wakeup_clear (&wakeup);
    errno = 0;
    if (c_wakeup_signal (&wakeup) != -1 || errno != EINVAL) {
        return 2;
    }
    return 0;
}
