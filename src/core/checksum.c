#include "checksum.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

static const uint32_t gsSha256Constants[64] = {
    UINT32_C (0x428a2f98), UINT32_C (0x71374491), UINT32_C (0xb5c0fbcf), UINT32_C (0xe9b5dba5), UINT32_C (0x3956c25b),
    UINT32_C (0x59f111f1), UINT32_C (0x923f82a4), UINT32_C (0xab1c5ed5), UINT32_C (0xd807aa98), UINT32_C (0x12835b01),
    UINT32_C (0x243185be), UINT32_C (0x550c7dc3), UINT32_C (0x72be5d74), UINT32_C (0x80deb1fe), UINT32_C (0x9bdc06a7),
    UINT32_C (0xc19bf174), UINT32_C (0xe49b69c1), UINT32_C (0xefbe4786), UINT32_C (0x0fc19dc6), UINT32_C (0x240ca1cc),
    UINT32_C (0x2de92c6f), UINT32_C (0x4a7484aa), UINT32_C (0x5cb0a9dc), UINT32_C (0x76f988da), UINT32_C (0x983e5152),
    UINT32_C (0xa831c66d), UINT32_C (0xb00327c8), UINT32_C (0xbf597fc7), UINT32_C (0xc6e00bf3), UINT32_C (0xd5a79147),
    UINT32_C (0x06ca6351), UINT32_C (0x14292967), UINT32_C (0x27b70a85), UINT32_C (0x2e1b2138), UINT32_C (0x4d2c6dfc),
    UINT32_C (0x53380d13), UINT32_C (0x650a7354), UINT32_C (0x766a0abb), UINT32_C (0x81c2c92e), UINT32_C (0x92722c85),
    UINT32_C (0xa2bfe8a1), UINT32_C (0xa81a664b), UINT32_C (0xc24b8b70), UINT32_C (0xc76c51a3), UINT32_C (0xd192e819),
    UINT32_C (0xd6990624), UINT32_C (0xf40e3585), UINT32_C (0x106aa070), UINT32_C (0x19a4c116), UINT32_C (0x1e376c08),
    UINT32_C (0x2748774c), UINT32_C (0x34b0bcb5), UINT32_C (0x391c0cb3), UINT32_C (0x4ed8aa4a), UINT32_C (0x5b9cca4f),
    UINT32_C (0x682e6ff3), UINT32_C (0x748f82ee), UINT32_C (0x78a5636f), UINT32_C (0x84c87814), UINT32_C (0x8cc70208),
    UINT32_C (0x90befffa), UINT32_C (0xa4506ceb), UINT32_C (0xbef9a3f7), UINT32_C (0xc67178f2)};

static uint32_t c_checksum_rotate_right (uint32_t value, unsigned int shift)
{
    return (value >> shift) | (value << (32 - shift));
}

static void c_checksum_transform (uint32_t state[8], const unsigned char block[64])
{
    uint32_t words[64];
    uint32_t working[8];
    size_t   index;

    for (index = 0; index < 16; ++index) {
        words[index] = ((uint32_t)block[index * 4] << 24) | ((uint32_t)block[index * 4 + 1] << 16) |
                       ((uint32_t)block[index * 4 + 2] << 8) | block[index * 4 + 3];
    }
    for (index = 16; index < 64; ++index) {
        uint32_t smallOne = c_checksum_rotate_right (words[index - 15], 7) ^
                            c_checksum_rotate_right (words[index - 15], 18) ^ (words[index - 15] >> 3);
        uint32_t smallTwo = c_checksum_rotate_right (words[index - 2], 17) ^
                            c_checksum_rotate_right (words[index - 2], 19) ^ (words[index - 2] >> 10);

        words[index] = words[index - 16] + smallOne + words[index - 7] + smallTwo;
    }
    memcpy (working, state, sizeof (working));
    for (index = 0; index < 64; ++index) {
        uint32_t sumOne = c_checksum_rotate_right (working[4], 6) ^ c_checksum_rotate_right (working[4], 11) ^
                          c_checksum_rotate_right (working[4], 25);
        uint32_t choice = (working[4] & working[5]) ^ (~working[4] & working[6]);
        uint32_t temporaryOne = working[7] + sumOne + choice + gsSha256Constants[index] + words[index];
        uint32_t sumTwo = c_checksum_rotate_right (working[0], 2) ^ c_checksum_rotate_right (working[0], 13) ^
                          c_checksum_rotate_right (working[0], 22);
        uint32_t majority = (working[0] & working[1]) ^ (working[0] & working[2]) ^ (working[1] & working[2]);
        uint32_t temporaryTwo = sumTwo + majority;
        working[7] = working[6];
        working[6] = working[5];
        working[5] = working[4];
        working[4] = working[3] + temporaryOne;
        working[3] = working[2];
        working[2] = working[1];
        working[1] = working[0];
        working[0] = temporaryOne + temporaryTwo;
    }
    for (index = 0; index < 8; ++index) {
        state[index] += working[index];
    }
}

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CChecksumContext CChecksumContext;

struct _CChecksumContext
{
    uint32_t      state[8];
    unsigned char block[64];
    uint64_t      bitLength;
    size_t        blockSize;
};
/* NOLINTEND(bugprone-reserved-identifier) */

static void c_checksum_init (CChecksumContext* context)
{
    static const uint32_t initialState[8] = {UINT32_C (0x6a09e667), UINT32_C (0xbb67ae85), UINT32_C (0x3c6ef372),
                                             UINT32_C (0xa54ff53a), UINT32_C (0x510e527f), UINT32_C (0x9b05688c),
                                             UINT32_C (0x1f83d9ab), UINT32_C (0x5be0cd19)};

    memcpy (context->state, initialState, sizeof (context->state));
    memset (context->block, 0, sizeof (context->block));
    context->bitLength = 0;
    context->blockSize = 0;
}

static int c_checksum_update (CChecksumContext* context, const void* data, size_t size)
{
    const unsigned char* input = (const unsigned char*)data;

    if (size > (UINT64_MAX - context->bitLength) / 8) {
        errno = EOVERFLOW;
        return -1;
    }
    context->bitLength += (uint64_t)size * 8;
    while (size != 0) {
        size_t copySize = sizeof (context->block) - context->blockSize;

        if (copySize > size) {
            copySize = size;
        }
        memcpy (context->block + context->blockSize, input, copySize);
        context->blockSize += copySize;
        input += copySize;
        size -= copySize;
        if (context->blockSize == sizeof (context->block)) {
            c_checksum_transform (context->state, context->block);
            context->blockSize = 0;
        }
    }
    return 0;
}

static void c_checksum_finish (CChecksumContext* context, unsigned char* digest)
{
    size_t index;

    context->block[context->blockSize++] = 0x80;
    if (context->blockSize > 56) {
        memset (context->block + context->blockSize, 0, sizeof (context->block) - context->blockSize);
        c_checksum_transform (context->state, context->block);
        context->blockSize = 0;
    }
    memset (context->block + context->blockSize, 0, 56 - context->blockSize);
    for (index = 0; index < 8; ++index) {
        context->block[63 - index] = (unsigned char)(context->bitLength >> (index * 8));
    }
    c_checksum_transform (context->state, context->block);
    for (index = 0; index < 8; ++index) {
        digest[index * 4] = (unsigned char)(context->state[index] >> 24);
        digest[index * 4 + 1] = (unsigned char)(context->state[index] >> 16);
        digest[index * 4 + 2] = (unsigned char)(context->state[index] >> 8);
        digest[index * 4 + 3] = (unsigned char)context->state[index];
    }
}

struct _CChecksumHmac
{
    CChecksumContext inner;
    unsigned char    outerPad[64];
};

CChecksumHmac* c_checksum_hmac_new (const void* key, size_t keySize)
{
    unsigned char        keyBlock[64] = {0};
    unsigned char        innerPad[64];
    unsigned char        keyDigest[C_SHA256_DIGEST_SIZE];
    CChecksumHmac*       context;
    const unsigned char* keyBytes = (const unsigned char*)key;
    size_t               index;

    if (key == NULL && keySize != 0) {
        errno = EINVAL;
        return NULL;
    }
    context = c_malloc (sizeof (*context));
    if (context == NULL)
        return NULL;
    if (keySize > sizeof (keyBlock)) {
        if (c_checksum_sha256 (key, keySize, keyDigest) != 0) {
            c_free (context);
            return NULL;
        }
        memcpy (keyBlock, keyDigest, sizeof (keyDigest));
    } else if (keySize != 0) {
        memcpy (keyBlock, keyBytes, keySize);
    }
    for (index = 0; index != sizeof (keyBlock); ++index) {
        innerPad[index] = (unsigned char)(keyBlock[index] ^ 0x36);
        context->outerPad[index] = (unsigned char)(keyBlock[index] ^ 0x5c);
    }
    c_checksum_init (&context->inner);
    if (c_checksum_update (&context->inner, innerPad, sizeof (innerPad)) != 0) {
        c_checksum_hmac_free (context);
        return NULL;
    }
    return context;
}

int c_checksum_hmac_update (CChecksumHmac* context, const void* data, size_t size)
{
    if (context == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return -1;
    }
    return c_checksum_update (&context->inner, data, size);
}

int c_checksum_hmac_final (const CChecksumHmac* context, unsigned char* digest)
{
    CChecksumContext inner;
    CChecksumContext outer;
    unsigned char    innerDigest[C_SHA256_DIGEST_SIZE];

    if (context == NULL || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    inner = context->inner;
    c_checksum_finish (&inner, innerDigest);
    c_checksum_init (&outer);
    if (c_checksum_update (&outer, context->outerPad, sizeof (context->outerPad)) != 0 ||
        c_checksum_update (&outer, innerDigest, sizeof (innerDigest)) != 0)
        return -1;
    c_checksum_finish (&outer, digest);
    return 0;
}

int c_checksum_hmac_reset (CChecksumHmac* context)
{
    unsigned char innerPad[64];
    size_t        index;

    if (context == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index != sizeof (innerPad); ++index)
        innerPad[index] = (unsigned char)(context->outerPad[index] ^ 0x6a);
    c_checksum_init (&context->inner);
    return c_checksum_update (&context->inner, innerPad, sizeof (innerPad));
}

CChecksumHmac* c_checksum_hmac_copy (const CChecksumHmac* context)
{
    CChecksumHmac* result;

    if (context == NULL) {
        errno = EINVAL;
        return NULL;
    }
    result = c_malloc (sizeof (*result));
    if (result == NULL)
        return NULL;
    memcpy (result, context, sizeof (*result));
    return result;
}

void c_checksum_hmac_free (CChecksumHmac* context)
{
    if (context != NULL) {
        memset (context, 0, sizeof (*context));
        c_free (context);
    }
}

int c_checksum_sha256 (const void* data, size_t size, unsigned char* digest)
{
    CChecksumContext context;

    if ((data == NULL && size != 0) || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_checksum_init (&context);
    if (c_checksum_update (&context, data, size) != 0) {
        return -1;
    }
    c_checksum_finish (&context, digest);
    return 0;
}

int c_checksum_hmac_sha256 (const void* key, size_t keySize, const void* data, size_t size, unsigned char* digest)
{
    unsigned char        keyBlock[64] = {0};
    unsigned char        innerPad[64];
    unsigned char        outerPad[64];
    unsigned char        innerDigest[C_SHA256_DIGEST_SIZE];
    CChecksumContext     context;
    const unsigned char* keyBytes = (const unsigned char*)key;
    size_t               index;

    if ((key == NULL && keySize != 0) || (data == NULL && size != 0) || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (keySize > sizeof (keyBlock)) {
        if (c_checksum_sha256 (key, keySize, keyBlock) != 0) {
            return -1;
        }
    } else if (keySize != 0) {
        memcpy (keyBlock, keyBytes, keySize);
    }
    for (index = 0; index < sizeof (keyBlock); ++index) {
        innerPad[index] = (unsigned char)(keyBlock[index] ^ 0x36);
        outerPad[index] = (unsigned char)(keyBlock[index] ^ 0x5c);
    }
    c_checksum_init (&context);
    if (c_checksum_update (&context, innerPad, sizeof (innerPad)) != 0 ||
        c_checksum_update (&context, data, size) != 0) {
        return -1;
    }
    c_checksum_finish (&context, innerDigest);
    c_checksum_init (&context);
    if (c_checksum_update (&context, outerPad, sizeof (outerPad)) != 0 ||
        c_checksum_update (&context, innerDigest, sizeof (innerDigest)) != 0) {
        return -1;
    }
    c_checksum_finish (&context, digest);
    return 0;
}
