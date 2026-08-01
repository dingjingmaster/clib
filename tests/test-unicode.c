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
    assert (c_unicode_is_whitespace (' '));
    assert (c_unicode_is_whitespace (0x2003));
    assert (c_unicode_is_whitespace (0x3000));
    assert (!c_unicode_is_whitespace ('A'));
    assert (!c_unicode_is_whitespace (0x200b));
    return 0;
}
