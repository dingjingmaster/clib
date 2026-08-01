#include <assert.h>
#include <errno.h>

#include <clib/hostname.h>

static void test_hostname_validate (void)
{
    size_t errorOffset;

    assert (c_hostname_validate (c_string_view_from_cstr ("www.example.com"), false, &errorOffset) == 0 &&
            errorOffset == 15);
    assert (c_hostname_validate (c_string_view_from_cstr ("example.com."), true, &errorOffset) == 0);
    errno = 0;
    assert (c_hostname_validate (c_string_view_from_cstr ("example.com."), false, &errorOffset) == -1 &&
            errno == EILSEQ && errorOffset == 11);
    errno = 0;
    assert (c_hostname_validate (c_string_view_from_cstr ("-example.com"), false, &errorOffset) == -1 &&
            errno == EILSEQ && errorOffset == 0);
    errno = 0;
    assert (c_hostname_validate (c_string_view_from_cstr ("example-.com"), false, &errorOffset) == -1 &&
            errno == EILSEQ && errorOffset == 0);
    errno = 0;
    assert (c_hostname_validate (c_string_view_from_cstr ("example_com"), false, &errorOffset) == -1 &&
            errno == EILSEQ && errorOffset == 7);
    errno = 0;
    assert (c_hostname_validate (c_string_view_from_cstr (""), false, &errorOffset) == -1 && errno == EILSEQ &&
            errorOffset == 0);
}

int main (void)
{
    test_hostname_validate ();
    return 0;
}
