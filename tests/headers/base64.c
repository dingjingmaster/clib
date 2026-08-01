#include <clib/base64.h>

#include <assert.h>
#include <string.h>

int main (void)
{
    char   encoded[8];
    char   decoded[3];
    size_t size;

    assert (c_base64_encode ("Man", 3, encoded, sizeof (encoded), &size) == 0);
    assert (strcmp (encoded, "TWFu") == 0);
    assert (c_base64_decode (encoded, 4, decoded, sizeof (decoded), &size) == 0);
    assert (size == 3 && memcmp (decoded, "Man", 3) == 0);
    return 0;
}
