#include <clib/atomic.h>

#include <assert.h>
#include <stdint.h>

int main (void)
{
    CAtomicInt     integer = 0;
    CAtomicUint    bits = 0;
    CAtomicPointer pointer;
    int            first = 1;
    int            second = 2;

    c_atomic_int_init (&integer, -3);
    assert (c_atomic_int_get (&integer) == -3);
    c_atomic_int_set (&integer, 4);
    c_atomic_int_inc (&integer);
    assert (c_atomic_int_get (&integer) == 5);
    assert (c_atomic_int_add (&integer, -2) == 5);
    assert (c_atomic_int_get (&integer) == 3);
    assert (!c_atomic_int_dec_and_test (&integer));
    assert (c_atomic_int_compare_exchange (&integer, 2, 1));
    assert (c_atomic_int_dec_and_test (&integer));
    assert (c_atomic_int_exchange (&integer, 7) == 0);

    c_atomic_uint_and (&bits, UINT32_MAX);
    assert (c_atomic_uint_or (&bits, 0x05u) == 0);
    assert (c_atomic_uint_xor (&bits, 0x01u) == 0x05u);
    assert (c_atomic_uint_and (&bits, 0x03u) == 0x04u);
    assert (bits == 0);

    c_atomic_pointer_init (&pointer, &first);
    assert (c_atomic_pointer_get (&pointer) == &first);
    assert (c_atomic_pointer_compare_exchange (&pointer, &first, &second));
    assert (c_atomic_pointer_exchange (&pointer, NULL) == &second);
    assert (c_atomic_pointer_get (&pointer) == NULL);

    return 0;
}
