#include <clib/base64.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

static void test_encode (void)
{
    static const unsigned char input[] = {0x66, 0x6f, 0x6f, 0xfb, 0xff};
    char                       output[16];
    size_t                     required = 0;

    assert (c_base64_encode (input, sizeof (input), output, sizeof (output), &required) == 0);
    assert (required == 8 && strcmp (output, "Zm9v+/8=") == 0);
    assert (c_base64_encode (NULL, 0, output, sizeof (output), &required) == 0);
    assert (required == 0 && output[0] == '\0');
    errno = 0;
    assert (c_base64_encode (input, sizeof (input), output, 8, &required) == -1 && errno == ERANGE);
    assert (required == 8);
}

static void test_decode (void)
{
    static const char input[] = "Zm9v+/8=";
    unsigned char     output[8] = {0};
    size_t            required = 0;

    assert (c_base64_decode (input, strlen (input), output, sizeof (output), &required) == 0);
    assert (required == 5 && memcmp (output, "foo\xfb\xff", 5) == 0);
    assert (c_base64_decode ("", 0, NULL, 0, &required) == 0 && required == 0);
    errno = 0;
    assert (c_base64_decode ("Zm=9", 4, output, sizeof (output), &required) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_base64_decode ("Zg==", 4, output, 0, &required) == -1 && errno == ERANGE && required == 1);
    errno = 0;
    assert (c_base64_decode ("Zg=", 3, output, sizeof (output), &required) == -1 && errno == EINVAL);
}

int main (void)
{
    test_encode ();
    test_decode ();
    return 0;
}
