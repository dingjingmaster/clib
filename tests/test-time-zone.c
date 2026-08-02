#include <clib/time-zone.h>

#include <assert.h>
#include <stdint.h>

int main (void)
{
    CTimeZone timezone;
    int32_t   offset;

    assert (c_timezone_init_utc (&timezone) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0 && offset == 0);
    assert (c_timezone_init_fixed (&timezone, 19800) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0 && offset == 19800);
    assert (c_timezone_init_fixed (&timezone, 86401) == -1);
    assert (c_timezone_init_current (&timezone) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0);
    assert (offset >= -86400 && offset <= 86400);
    return 0;
}
