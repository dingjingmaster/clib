#include <clib/atomic.h>

int main (void)
{
    CAtomicInt value = 0;
    c_atomic_int_inc (&value);
    return c_atomic_int_get (&value) == 1 ? 0 : 1;
}
