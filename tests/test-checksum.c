#include <clib/checksum.h>
#include <clib/memory.h>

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

static void test_sha1_vector (const char* input, const char* expected)
{
    static const char digits[] = "0123456789abcdef";
    unsigned char     digest[C_SHA1_DIGEST_SIZE];
    char              actual[C_SHA1_DIGEST_SIZE * 2 + 1];
    size_t            index;

    assert (c_checksum_sha1 (input, strlen (input), digest) == 0);
    for (index = 0; index < C_SHA1_DIGEST_SIZE; ++index) {
        actual[index * 2] = digits[digest[index] >> 4];
        actual[index * 2 + 1] = digits[digest[index] & 0x0f];
    }
    actual[sizeof (actual) - 1] = '\0';
    assert (strcmp (actual, expected) == 0);
}

static void test_md5_vector (const char* input, const char* expected)
{
    static const char digits[] = "0123456789abcdef";
    unsigned char     digest[C_MD5_DIGEST_SIZE];
    char              actual[C_MD5_DIGEST_SIZE * 2 + 1];
    size_t            index;

    assert (c_checksum_md5 (input, strlen (input), digest) == 0);
    for (index = 0; index < C_MD5_DIGEST_SIZE; ++index) {
        actual[index * 2] = digits[digest[index] >> 4];
        actual[index * 2 + 1] = digits[digest[index] & 0x0f];
    }
    actual[sizeof (actual) - 1] = '\0';
    assert (strcmp (actual, expected) == 0);
}

static void test_sha1_streaming (void)
{
    CChecksumSha1* context;
    unsigned char  digest[C_SHA1_DIGEST_SIZE];
    unsigned char  expected[C_SHA1_DIGEST_SIZE];

    context = c_checksum_sha1_new ();
    assert (context != NULL);
    assert (c_checksum_sha1_update (context, "a", 1) == 0);
    assert (c_checksum_sha1_update (context, "bc", 2) == 0);
    assert (c_checksum_sha1_final (context, digest) == 0);
    assert (c_checksum_sha1 ("abc", 3, expected) == 0 && memcmp (digest, expected, sizeof (digest)) == 0);
    assert (c_checksum_sha1_reset (context) == 0);
    assert (c_checksum_sha1_update (context, "prefix", 6) == 0);
    {
        CChecksumSha1* copy = c_checksum_sha1_copy (context);
        assert (copy != NULL);
        assert (c_checksum_sha1_update (context, "-a", 2) == 0);
        assert (c_checksum_sha1_update (copy, "-b", 2) == 0);
        assert (c_checksum_sha1_final (context, digest) == 0);
        assert (c_checksum_sha1_final (copy, expected) == 0 && memcmp (digest, expected, sizeof (digest)) != 0);
        c_checksum_sha1_free (copy);
    }
    c_checksum_sha1_free (context);
}

static void test_sha512_vectors (void)
{
    static const char digits[] = "0123456789abcdef";
    unsigned char     sha384[C_SHA384_DIGEST_SIZE];
    unsigned char     sha512[C_SHA512_DIGEST_SIZE];
    char              actual[129];
    size_t            index;

    assert (c_checksum_sha384 ("abc", 3, sha384) == 0);
    assert (c_checksum_sha512 ("abc", 3, sha512) == 0);
    for (index = 0; index < C_SHA384_DIGEST_SIZE; ++index) {
        actual[index * 2] = digits[sha384[index] >> 4];
        actual[index * 2 + 1] = digits[sha384[index] & 0x0f];
    }
    actual[C_SHA384_DIGEST_SIZE * 2] = '\0';
    assert (
        strcmp (actual,
                "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7") ==
        0);
    for (index = 0; index < C_SHA512_DIGEST_SIZE; ++index) {
        actual[index * 2] = digits[sha512[index] >> 4];
        actual[index * 2 + 1] = digits[sha512[index] & 0x0f];
    }
    actual[C_SHA512_DIGEST_SIZE * 2] = '\0';
    assert (strcmp (actual, "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3"
                            "feebbd454d4423643ce80e2a9ac94fa54ca49f") == 0);
}

static void test_generic_streaming (void)
{
    static const CChecksumType types[] = {C_CHECKSUM_MD5,    C_CHECKSUM_SHA1,   C_CHECKSUM_SHA256,
                                          C_CHECKSUM_SHA384, C_CHECKSUM_SHA512, C_CHECKSUM_CRC32};
    size_t                     index;

    for (index = 0; index < sizeof (types) / sizeof (types[0]); ++index) {
        unsigned char expected[C_SHA512_DIGEST_SIZE];
        unsigned char actual[C_SHA512_DIGEST_SIZE];
        CChecksum*    context;
        CChecksum*    copy;
        size_t        digestSize = c_checksum_get_digest_size (types[index]);

        context = c_checksum_new (types[index]);
        assert (context != NULL);
        memset (actual, 0xa5, sizeof (actual));
        assert (c_checksum_final (context, actual) == 0);
        assert (c_checksum_final (context, expected) == 0 && memcmp (actual, expected, digestSize) == 0);
        assert (c_checksum_update (context, "a", 1) == 0);
        copy = c_checksum_copy (context);
        assert (copy != NULL);
        assert (c_checksum_update (context, "bc", 2) == 0);
        assert (c_checksum_update (copy, "bd", 2) == 0);
        assert (c_checksum_final (context, actual) == 0);
        assert (c_checksum_final (copy, expected) == 0);
        assert (memcmp (actual, expected, digestSize) != 0);
        assert (c_checksum_reset (context) == 0);
        assert (c_checksum_update (context, "abc", 3) == 0);
        assert (c_checksum_final (context, actual) == 0);
        assert (c_checksum_final (context, expected) == 0 && memcmp (actual, expected, digestSize) == 0);
        c_checksum_free (copy);
        c_checksum_free (context);
    }
    assert (c_checksum_get_digest_size ((CChecksumType)99) == 0);
    assert (c_checksum_new ((CChecksumType)99) == NULL && errno == EINVAL);
}

static void test_crc32_vector (void)
{
    unsigned char digest[C_CRC32_DIGEST_SIZE];

    assert (c_checksum_crc32 ("123456789", 9, digest) == 0);
    assert (digest[0] == 0xcb && digest[1] == 0xf4 && digest[2] == 0x39 && digest[3] == 0x26);
    {
        CChecksum* context = c_checksum_new (C_CHECKSUM_CRC32);
        assert (context != NULL);
        assert (c_checksum_update (context, "1234", 4) == 0);
        assert (c_checksum_update (context, "56789", 5) == 0);
        assert (c_checksum_final (context, digest) == 0);
        assert (digest[0] == 0xcb && digest[1] == 0xf4 && digest[2] == 0x39 && digest[3] == 0x26);
        c_checksum_free (context);
    }
    {
        unsigned char md5Digest[C_MD5_DIGEST_SIZE];
        CChecksum*    context = c_checksum_new (C_CHECKSUM_MD5);
        assert (context != NULL);
        assert (c_checksum_update (context, "a", 1) == 0);
        assert (c_checksum_update (context, "bc", 2) == 0);
        assert (c_checksum_final (context, md5Digest) == 0);
        assert (md5Digest[0] == 0x90 && md5Digest[1] == 0x01 && md5Digest[2] == 0x50 && md5Digest[3] == 0x98);
        c_checksum_free (context);
    }
    {
        unsigned char sha256Digest[C_SHA256_DIGEST_SIZE];
        CChecksum*    context = c_checksum_new (C_CHECKSUM_SHA256);
        assert (context != NULL);
        assert (c_checksum_update (context, "a", 1) == 0);
        assert (c_checksum_update (context, "bc", 2) == 0);
        assert (c_checksum_final (context, sha256Digest) == 0);
        assert (sha256Digest[0] == 0xba && sha256Digest[1] == 0x78 && sha256Digest[2] == 0x16 &&
                sha256Digest[3] == 0xbf);
        c_checksum_free (context);
    }
    {
        unsigned char digest384[C_SHA384_DIGEST_SIZE];
        unsigned char digest512[C_SHA512_DIGEST_SIZE];
        CChecksum*    context384 = c_checksum_new (C_CHECKSUM_SHA384);
        CChecksum*    context512 = c_checksum_new (C_CHECKSUM_SHA512);
        assert (context384 != NULL && context512 != NULL);
        assert (c_checksum_update (context384, "a", 1) == 0 && c_checksum_update (context512, "a", 1) == 0);
        assert (c_checksum_update (context384, "bc", 2) == 0 && c_checksum_update (context512, "bc", 2) == 0);
        assert (c_checksum_final (context384, digest384) == 0 && c_checksum_final (context512, digest512) == 0);
        assert (digest384[0] == 0xcb && digest384[1] == 0x00 && digest384[2] == 0x75 && digest384[3] == 0x3f);
        assert (digest512[0] == 0xdd && digest512[1] == 0xaf && digest512[2] == 0x35 && digest512[3] == 0xa1);
        c_checksum_free (context384);
        c_checksum_free (context512);
    }
    {
        unsigned char sha1Digest[C_SHA1_DIGEST_SIZE];
        CChecksum*    context = c_checksum_new (C_CHECKSUM_SHA1);
        assert (context != NULL);
        assert (c_checksum_update (context, "a", 1) == 0);
        assert (c_checksum_update (context, "bc", 2) == 0);
        assert (c_checksum_final (context, sha1Digest) == 0);
        assert (sha1Digest[0] == 0xa9 && sha1Digest[1] == 0x99 && sha1Digest[2] == 0x3e && sha1Digest[3] == 0x36);
        c_checksum_free (context);
    }
}

static void test_checksum_hex (void)
{
    CChecksum* context = c_checksum_new (C_CHECKSUM_SHA256);
    char       text[65];
    char*      owned;
    size_t     required = 0;

    assert (context != NULL);
    assert (c_checksum_update (context, "abc", 3) == 0);
    assert (c_checksum_final_hex (context, text, sizeof (text), &required) == 0);
    assert (required == 64 && strcmp (text, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);
    assert (c_checksum_get_string (context, &owned) == 0);
    assert (strcmp (owned, text) == 0);
    c_free (owned);
    assert (c_checksum_get_string (context, &owned) == 0);
    assert (strcmp (owned, text) == 0);
    c_free (owned);
    errno = 0;
    assert (c_checksum_final_hex (context, text, 4, &required) == -1 && errno == ERANGE && required == 64 &&
            text[3] == '\0');
    errno = 0;
    assert (c_checksum_get_string (context, NULL) == -1 && errno == EINVAL);
    c_checksum_free (context);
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
    size_t                     required;
    char                       text[4];

    test_vector ("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    test_vector ("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    test_sha1_vector ("", "da39a3ee5e6b4b0d3255bfef95601890afd80709");
    test_sha1_vector ("abc", "a9993e364706816aba3e25717850c26c9cd0d89d");
    test_md5_vector ("", "d41d8cd98f00b204e9800998ecf8427e");
    test_md5_vector ("abc", "900150983cd24fb0d6963f7d28e17f72");
    test_sha1_streaming ();
    test_sha512_vectors ();
    test_generic_streaming ();
    test_crc32_vector ();
    test_hmac_vector (repeatedKey, sizeof (repeatedKey), "Hi There", 8,
                      "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
    test_hmac_vector ("Jefe", 4, "what do ya want for nothing?", 28,
                      "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
    test_hmac_streaming ();
    test_checksum_hex ();
    errno = 0;
    assert (c_checksum_sha256 (NULL, 1, digest) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_checksum_sha256 (NULL, 0, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_checksum_sha1 (NULL, 1, digest) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_checksum_md5 (NULL, 1, digest) == -1 && errno == EINVAL);
    assert (c_checksum_sha1_update (NULL, NULL, 0) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_checksum_hmac_sha256 (NULL, 1, "x", 1, digest) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_checksum_final (NULL, digest) == -1 && errno == EINVAL);
    errno = 0;
    required = 23;
    assert (c_checksum_final_hex (NULL, text, sizeof (text), &required) == -1 && errno == EINVAL && required == 23);
    {
        CChecksum*     context = c_checksum_new (C_CHECKSUM_SHA256);
        CChecksumSha1* sha1 = c_checksum_sha1_new ();
        CChecksumHmac* hmac = c_checksum_hmac_new ("key", 3);
        assert (context != NULL && sha1 != NULL && hmac != NULL);
        errno = 0;
        assert (c_checksum_final (context, NULL) == -1 && errno == EINVAL);
        errno = 0;
        assert (c_checksum_sha1_final (sha1, NULL) == -1 && errno == EINVAL);
        errno = 0;
        assert (c_checksum_hmac_final (hmac, NULL) == -1 && errno == EINVAL);
        c_checksum_free (context);
        c_checksum_sha1_free (sha1);
        c_checksum_hmac_free (hmac);
    }
    return 0;
}
