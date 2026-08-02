#include <clib/cond.h>

int main (void)
{
    CCond condition = {0};
    return c_cond_init (&condition) ? (c_cond_clear (&condition), 0) : 1;
}
