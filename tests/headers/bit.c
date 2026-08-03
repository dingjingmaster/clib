#include <clib/bit.h>

int main (void)
{
    return c_bit_storage (1UL) == 1 ? 0 : 1;
}
