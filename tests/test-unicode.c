#include <clib/unicode.h>

#include <assert.h>

int main (void)
{
    assert (c_unicode_is_scalar (0));
    assert (c_unicode_is_scalar (0x10ffff));
    assert (!c_unicode_is_scalar (0xd800));
    assert (!c_unicode_is_scalar (0x110000));
    assert (c_unicode_is_noncharacter (0xfdd0));
    assert (c_unicode_is_noncharacter (0x10ffff));
    assert (!c_unicode_is_noncharacter (0x10fffd));
    return 0;
}
