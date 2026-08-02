#include <clib/timer.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>

int main (void)
{
    CTimer  timer;
    int64_t elapsedUs;

    errno = 0;
    assert (c_timer_init (NULL) == -1 && errno == EINVAL);
    assert (c_timer_init (&timer) == 0);
    assert (!c_timer_is_active (&timer));
    assert (c_timer_elapsed_us (&timer, &elapsedUs) == 0 && elapsedUs == 0);
    assert (c_timer_start (&timer) == 0);
    assert (c_timer_is_active (&timer));
    assert (c_timer_elapsed_us (&timer, &elapsedUs) == 0);
    assert (elapsedUs >= 0);
    assert (c_timer_stop (&timer) == 0);
    assert (!c_timer_is_active (&timer));
    assert (c_timer_elapsed_us (&timer, &elapsedUs) == 0);
    assert (elapsedUs >= 0);
    assert (c_timer_continue (&timer) == 0);
    assert (c_timer_reset (&timer) == 0);
    assert (c_timer_is_active (&timer));
    c_timer_clear (&timer);
    assert (!c_timer_is_active (&timer));
    return 0;
}
