#include <clib/date-time.h>

#include <assert.h>
#include <stdint.h>

int main (void)
{
    CDateTime dateTime;
    CDateTime shifted;
    CDate     date;
    CDate     resultDate;
    int64_t   unixUs;
    uint32_t  hour;
    uint32_t  minute;
    uint32_t  second;
    uint32_t  microsecond;
    int32_t   offset;

    assert (c_date_init (&date, 1970, 1, 1));
    assert (c_datetime_init_utc (&dateTime, &date, 0, 0, 0, 0) == 0);
    assert (c_datetime_to_unix_us (&dateTime, &unixUs) == 0 && unixUs == 0);
    assert (c_datetime_get_date (&dateTime, &resultDate) == 0 && c_date_compare (&date, &resultDate) == 0);
    assert (c_datetime_get_time (&dateTime, &hour, &minute, &second, &microsecond) == 0);
    assert (hour == 0 && minute == 0 && second == 0 && microsecond == 0);
    assert (c_datetime_init_offset (&shifted, &date, 1, 0, 0, 0, 3600) == 0);
    assert (c_datetime_to_unix_us (&shifted, &unixUs) == 0 && unixUs == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == 3600);
    assert (c_datetime_compare (&dateTime, &shifted) == 0);
    assert (c_datetime_add_us (&dateTime, 1000001) == 0);
    assert (c_datetime_get_time (&dateTime, &hour, &minute, &second, &microsecond) == 0);
    assert (second == 1 && microsecond == 1);
    assert (c_datetime_from_unix_us (&shifted, -1) == 0);
    assert (c_datetime_get_date (&shifted, &resultDate) == 0);
    assert (resultDate.year == 1969 && resultDate.month == 12 && resultDate.day == 31);
    return 0;
}
