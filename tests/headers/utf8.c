#include <clib/utf8.h>

#include <assert.h>

int main (void)
{
    uint32_t codePoint;
    size_t   width;

    assert (c_utf8_decode (c_string_view_from_cstr ("x"), &codePoint, &width) == 0);
    return 0;
}
