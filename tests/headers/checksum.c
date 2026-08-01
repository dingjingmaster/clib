#include <clib/checksum.h>

#include <assert.h>

int main (void)
{
    unsigned char digest[C_SHA256_DIGEST_SIZE];

    assert (c_checksum_sha256 ("abc", 3, digest) == 0);
    assert (digest[0] == 0xba && digest[31] == 0xad);
    return 0;
}
