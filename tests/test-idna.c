#include <assert.h>
#include <errno.h>
#include <string.h>

#include <clib/idna.h>

static void test_idna (void)
{
    char   output[256];
    size_t required;
    size_t errorOffset;

    assert (c_idna_to_ascii (c_string_view_from_cstr ("bücher.de"), output, sizeof (output), &required, &errorOffset) ==
            0);
    assert (required == strlen ("xn--bcher-kva.de") && memcmp (output, "xn--bcher-kva.de", required) == 0);
    assert (c_idna_to_ascii (c_string_view_from_cstr ("例え.テスト"), output, sizeof (output), &required,
                             &errorOffset) == 0);
    assert (required == strlen ("xn--r8jz45g.xn--zckzah") && memcmp (output, "xn--r8jz45g.xn--zckzah", required) == 0);
    errno = 0;
    assert (c_idna_to_ascii (c_string_view_from_cstr ("BÜCHER.DE"), output, sizeof (output), &required, &errorOffset) ==
                -1 &&
            errno == EILSEQ);
    errno = 0;
    assert (c_idna_to_ascii (c_string_view_from_cstr ("bücher.de"), output, 4, &required, &errorOffset) == -1 &&
            errno == ERANGE && required == strlen ("xn--bcher-kva.de"));
}

int main (void)
{
    test_idna ();
    return 0;
}
