#include "bit.h"

int c_bit_nth_lsf (unsigned long mask, int nthBit)
{
    int index;

    index = nthBit + 1;
    if (index < 0)
        index = 0;
    for (; index < (int)(sizeof (mask) * CHAR_BIT); ++index)
        if ((mask & (1UL << index)) != 0)
            return index;
    return -1;
}

int c_bit_nth_msf (unsigned long mask, int nthBit)
{
    int index;

    index = nthBit < 0 || nthBit >= (int)(sizeof (mask) * CHAR_BIT) ? (int)(sizeof (mask) * CHAR_BIT) - 1 : nthBit - 1;
    for (; index >= 0; --index)
        if ((mask & (1UL << index)) != 0)
            return index;
    return -1;
}

int c_bit_storage (unsigned long number)
{
    int bits = 1;

    while (number > 1) {
        number >>= 1;
        ++bits;
    }
    return bits;
}
