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
    assert (c_idna_to_unicode (c_string_view_from_cstr ("xn--bcher-kva.de"), output, sizeof (output), &required,
                               &errorOffset) == 0);
    assert (required == strlen ("bücher.de") && memcmp (output, "bücher.de", required) == 0);
    assert (c_idna_to_unicode (c_string_view_from_cstr ("xn--r8jz45g.xn--zckzah"), output, sizeof (output), &required,
                               &errorOffset) == 0);
    assert (required == strlen ("例え.テスト") && memcmp (output, "例え.テスト", required) == 0);
    errno = 0;
    assert (c_idna_to_unicode (c_string_view_from_cstr ("xn--"), output, sizeof (output), &required, &errorOffset) ==
                -1 &&
            errno == EILSEQ);
    errno = 0;
    assert (c_idna_to_ascii (c_string_view_from_cstr ("BÜCHER.DE"), output, sizeof (output), &required, &errorOffset) ==
                -1 &&
            errno == EILSEQ);
    errno = 0;
    assert (c_idna_to_ascii (c_string_view_from_cstr ("bücher.de"), output, 4, &required, &errorOffset) == -1 &&
            errno == ERANGE && required == strlen ("xn--bcher-kva.de"));
    assert (c_idna_uts46_to_ascii (c_string_view_from_cstr ("BÜCHER.DE"), output, sizeof (output), &required,
                                   &errorOffset) == 0);
    assert (required == strlen ("xn--bcher-kva.de") && memcmp (output, "xn--bcher-kva.de", required) == 0);
    assert (c_idna_uts46_to_ascii (c_string_view_from_cstr ("faß.de"), output, sizeof (output), &required,
                                   &errorOffset) == 0);
    assert (required == strlen ("xn--fa-hia.de") && memcmp (output, "xn--fa-hia.de", required) == 0);
    assert (c_idna_uts46_to_ascii (c_string_view_from_cstr ("a\uFE0Fb.de"), output, sizeof (output), &required,
                                   &errorOffset) == 0);
    assert (required == strlen ("ab.de") && memcmp (output, "ab.de", required) == 0);
    assert (c_idna_uts46_to_unicode (c_string_view_from_cstr ("BÜCHER.DE"), output, sizeof (output), &required,
                                     &errorOffset) == 0);
    assert (required == strlen ("bücher.de") && memcmp (output, "bücher.de", required) == 0);
    assert (c_idna_uts46_to_unicode (c_string_view_from_cstr ("faß.de"), output, sizeof (output), &required,
                                     &errorOffset) == 0);
    assert (required == strlen ("faß.de") && memcmp (output, "faß.de", required) == 0);
}

int main (void)
{
    test_idna ();
    return 0;
}
