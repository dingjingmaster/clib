#include <clib/date.h>

int main (void)
{
    CDate date;
    return c_date_init (&date, 2000, 2, 29) ? 0 : 1;
}
