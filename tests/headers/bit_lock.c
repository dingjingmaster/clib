#include <clib/bit-lock.h>

int main (void)
{
    CAtomicUint value = 0;
    c_bit_lock (&value, 0);
    c_bit_unlock (&value, 0);
    return 0;
}
