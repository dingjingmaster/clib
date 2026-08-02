#include "timer.h"

#include "time.h"

#include <errno.h>
#include <stdint.h>

static int c_timer_now (int64_t* nowUs)
{
    return c_time_monotonic_us (nowUs);
}

int c_timer_init (CTimer* timer)
{
    if (timer == NULL) {
        errno = EINVAL;
        return -1;
    }
    timer->startUs = 0;
    timer->elapsedUs = 0;
    timer->active = false;
    return 0;
}

void c_timer_clear (CTimer* timer)
{
    if (timer != NULL) {
        timer->startUs = 0;
        timer->elapsedUs = 0;
        timer->active = false;
    }
}

int c_timer_start (CTimer* timer)
{
    int64_t nowUs;

    if (timer == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timer_now (&nowUs) != 0)
        return -1;
    timer->startUs = nowUs;
    timer->elapsedUs = 0;
    timer->active = true;
    return 0;
}

int c_timer_stop (CTimer* timer)
{
    int64_t nowUs;
    int64_t delta;

    if (timer == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!timer->active)
        return 0;
    if (c_timer_now (&nowUs) != 0)
        return -1;
    if (nowUs < timer->startUs || INT64_MAX - timer->elapsedUs < nowUs - timer->startUs) {
        errno = ERANGE;
        return -1;
    }
    delta = nowUs - timer->startUs;
    timer->elapsedUs += delta;
    timer->active = false;
    return 0;
}

int c_timer_continue (CTimer* timer)
{
    int64_t nowUs;

    if (timer == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (timer->active)
        return 0;
    if (c_timer_now (&nowUs) != 0)
        return -1;
    timer->startUs = nowUs;
    timer->active = true;
    return 0;
}

int c_timer_reset (CTimer* timer)
{
    if (c_timer_init (timer) != 0)
        return -1;
    return c_timer_start (timer);
}

int c_timer_elapsed_us (const CTimer* timer, int64_t* elapsedUs)
{
    int64_t nowUs;
    int64_t value;

    if (timer == NULL || elapsedUs == NULL) {
        errno = EINVAL;
        return -1;
    }
    value = timer->elapsedUs;
    if (timer->active) {
        if (c_timer_now (&nowUs) != 0)
            return -1;
        if (nowUs < timer->startUs || INT64_MAX - value < nowUs - timer->startUs) {
            errno = ERANGE;
            return -1;
        }
        value += nowUs - timer->startUs;
    }
    *elapsedUs = value;
    return 0;
}

bool c_timer_is_active (const CTimer* timer)
{
    return timer != NULL && timer->active;
}
