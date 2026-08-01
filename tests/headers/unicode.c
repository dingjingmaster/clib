#include <clib/unicode.h>

#include <assert.h>

int main (void)
{
    assert (c_unicode_is_scalar ('A'));
    return 0;
}
