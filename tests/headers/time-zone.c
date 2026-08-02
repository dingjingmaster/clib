#include <clib/time-zone.h>

int main (void)
{
    CTimeZone timezone;
    return c_timezone_init_utc (&timezone);
}
