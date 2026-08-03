#include <clib/bit.h>

#include <assert.h>

int main (void)
{
    assert (c_bit_nth_lsf (0x84UL, -1) == 2);
    assert (c_bit_nth_lsf (0x84UL, 2) == 7);
    assert (c_bit_nth_lsf (0x84UL, 7) == -1);
    assert (c_bit_nth_msf (0x84UL, -1) == 7);
    assert (c_bit_nth_msf (0x84UL, 7) == 2);
    assert (c_bit_nth_msf (0x84UL, 2) == -1);
    assert (c_bit_storage (0) == 1);
    assert (c_bit_storage (1) == 1);
    assert (c_bit_storage (2) == 2);
    assert (c_bit_storage (255) == 8);
    return 0;
}
