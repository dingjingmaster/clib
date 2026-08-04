#include <clib/checksum.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

static void test_vector (const char* input, const char* expected)
{
    static const char digits[] = "0123456789abcdef";
    unsigned char     digest[C_SHA256_DIGEST_SIZE];
    char              actual[C_SHA256_DIGEST_SIZE * 2 + 1];
    size_t            index;

    assert (c_checksum_sha256 (input, strlen (input), digest) == 0);
    for (index = 0; index < C_SHA256_DIGEST_SIZE; ++index) {
        actual[index * 2] = digits[digest[index] >> 4];
        actual[index * 2 + 1] = digits[digest[index] & 0x0f];
    }
    actual[sizeof (actual) - 1] = '\0';
    assert (strcmp (actual, expected) == 0);
}

static void test_hmac_vector (const void* key, size_t keySize, const void* input, size_t inputSize,
                              const char* expected)
{
    static const char digits[] = "0123456789abcdef";
    unsigned char     digest[C_SHA256_DIGEST_SIZE];
    char              actual[C_SHA256_DIGEST_SIZE * 2 + 1];
    size_t            index;

    assert (c_checksum_hmac_sha256 (key, keySize, input, inputSize, digest) == 0);
    for (index = 0; index < C_SHA256_DIGEST_SIZE; ++index) {
        actual[index * 2] = digits[digest[index] >> 4];
        actual[index * 2 + 1] = digits[digest[index] & 0x0f];
    }
    actual[sizeof (actual) - 1] = '\0';
    assert (strcmp (actual, expected) == 0);
}

static void test_hmac_streaming (void)
{
    CChecksumHmac* context;
    unsigned char  digest[C_SHA256_DIGEST_SIZE];
    unsigned char  repeated[C_SHA256_DIGEST_SIZE];

    context = c_checksum_hmac_new ("Jefe", 4);
    assert (context != NULL);
    assert (c_checksum_hmac_update (context, "what do ya ", 11) == 0);
    assert (c_checksum_hmac_update (context, "want for nothing?", 17) == 0);
    assert (c_checksum_hmac_final (context, digest) == 0);
    assert (c_checksum_hmac_final (context, repeated) == 0 && memcmp (digest, repeated, sizeof (digest)) == 0);
    assert (c_checksum_hmac_reset (context) == 0);
    assert (c_checksum_hmac_update (context, "abc", 3) == 0);
    assert (c_checksum_hmac_final (context, digest) == 0);
    assert (c_checksum_hmac_sha256 ("Jefe", 4, "abc", 3, repeated) == 0 &&
            memcmp (digest, repeated, sizeof (digest)) == 0);
    assert (c_checksum_hmac_reset (context) == 0);
    assert (c_checksum_hmac_update (context, "prefix-a", 8) == 0);
    {
        CChecksumHmac* copy = c_checksum_hmac_copy (context);
        assert (copy != NULL);
        assert (c_checksum_hmac_update (context, "one", 3) == 0);
        assert (c_checksum_hmac_update (copy, "two", 3) == 0);
        assert (c_checksum_hmac_final (context, digest) == 0);
        assert (c_checksum_hmac_final (copy, repeated) == 0 && memcmp (digest, repeated, sizeof (digest)) != 0);
        c_checksum_hmac_free (copy);
    }
    c_checksum_hmac_free (context);
    errno = 0;
    assert (c_checksum_hmac_update (NULL, NULL, 0) == -1 && errno == EINVAL);
    assert (c_checksum_hmac_reset (NULL) == -1 && errno == EINVAL);
    assert (c_checksum_hmac_copy (NULL) == NULL && errno == EINVAL);
}

int main (void)
{
    static const unsigned char repeatedKey[20] = {0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b,
                                                  0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b};
    unsigned char              digest[C_SHA256_DIGEST_SIZE];

    test_vector ("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    test_vector ("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    test_hmac_vector (repeatedKey, sizeof (repeatedKey), "Hi There", 8,
                      "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
    test_hmac_vector ("Jefe", 4, "what do ya want for nothing?", 28,
                      "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
    test_hmac_streaming ();
    errno = 0;
    assert (c_checksum_sha256 (NULL, 1, digest) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_checksum_sha256 (NULL, 0, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_checksum_hmac_sha256 (NULL, 1, "x", 1, digest) == -1 && errno == EINVAL);
    return 0;
}
