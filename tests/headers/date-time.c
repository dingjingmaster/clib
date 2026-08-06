#include <clib/date-time.h>

int main (void)
{
    CDateTime            dateTime;
    CDate                date;
    CDateTimeLocalStatus status;

    return c_date_init (&date, 1970, 1, 1) == true && c_datetime_init_utc (&dateTime, &date, 0, 0, 0, 0) == 0 &&
                   c_datetime_init_timezone_full (NULL, NULL, &date, 0, 0, 0, 0, C_DATETIME_LOCAL_CHOICE_REJECT,
                                                  &status) == -1
               ? 0
               : 1;
}
