#include <clib/date-time.h>

int main (void)
{
    CDateTime dateTime;
    CDate     date;
    return c_date_init (&date, 1970, 1, 1) == true && c_datetime_init_utc (&dateTime, &date, 0, 0, 0, 0) == 0 ? 0 : 1;
}
