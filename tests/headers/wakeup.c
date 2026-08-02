#include <clib/wakeup.h>

int main (void)
{
    CWakeup wakeup;
    (void)c_wakeup_init (&wakeup);
    c_wakeup_clear (&wakeup);
    return 0;
}
