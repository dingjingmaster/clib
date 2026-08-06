#include "checksum.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

typedef struct _CChecksumContext CChecksumContext;

struct _CChecksumContext
{
    uint32_t      state[8];
    unsigned char block[64];
    uint64_t      bitLength;
    size_t        blockSize;
};

static void c_checksum_init (CChecksumContext* context);
static int  c_checksum_sha256_context_update (CChecksumContext* context, const void* data, size_t size);
static void c_checksum_finish (CChecksumContext* context, unsigned char* digest);

static uint32_t c_checksum_sha1_rotate_left (uint32_t value, unsigned int shift)
{
    return (value << shift) | (value >> (32 - shift));
}

static void c_checksum_sha1_transform (uint32_t state[5], const unsigned char block[64])
{
    static const uint32_t constants[] = {UINT32_C (0x5a827999), UINT32_C (0x6ed9eba1), UINT32_C (0x8f1bbcdc),
                                         UINT32_C (0xca62c1d6)};
    uint32_t              words[80];
    uint32_t              working[5];
    size_t                index;

    for (index = 0; index < 16; ++index)
        words[index] = ((uint32_t)block[index * 4] << 24) | ((uint32_t)block[index * 4 + 1] << 16) |
                       ((uint32_t)block[index * 4 + 2] << 8) | block[index * 4 + 3];
    for (index = 16; index < 80; ++index)
        words[index] = c_checksum_sha1_rotate_left (
            words[index - 3] ^ words[index - 8] ^ words[index - 14] ^ words[index - 16], 1);
    memcpy (working, state, sizeof (working));
    for (index = 0; index < 80; ++index) {
        uint32_t function;
        uint32_t temporary;
        if (index < 20)
            function = (working[1] & working[2]) | (~working[1] & working[3]);
        else if (index < 40 || index >= 60)
            function = working[1] ^ working[2] ^ working[3];
        else
            function = (working[1] & working[2]) | (working[1] & working[3]) | (working[2] & working[3]);
        temporary =
            c_checksum_sha1_rotate_left (working[0], 5) + function + working[4] + constants[index / 20] + words[index];
        working[4] = working[3];
        working[3] = working[2];
        working[2] = c_checksum_sha1_rotate_left (working[1], 30);
        working[1] = working[0];
        working[0] = temporary;
    }
    for (index = 0; index < 5; ++index)
        state[index] += working[index];
}

int c_checksum_sha1 (const void* data, size_t size, unsigned char* digest)
{
    static const uint32_t initialState[] = {UINT32_C (0x67452301), UINT32_C (0xefcdab89), UINT32_C (0x98badcfe),
                                            UINT32_C (0x10325476), UINT32_C (0xc3d2e1f0)};
    uint32_t              state[5];
    const unsigned char*  input = (const unsigned char*)data;
    unsigned char         block[64];
    uint64_t              bitLength;
    size_t                blockSize;
    size_t                copySize;
    size_t                index;

    if ((data == NULL && size != 0) || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (size > UINT64_MAX / 8) {
        errno = EOVERFLOW;
        return -1;
    }
    memcpy (state, initialState, sizeof (state));
    bitLength = (uint64_t)size * 8;
    blockSize = 0;
    while (size != 0) {
        copySize = sizeof (block) - blockSize;
        if (copySize > size)
            copySize = size;
        memcpy (block + blockSize, input, copySize);
        blockSize += copySize;
        input += copySize;
        size -= copySize;
        if (blockSize == sizeof (block)) {
            c_checksum_sha1_transform (state, block);
            blockSize = 0;
        }
    }
    block[blockSize++] = 0x80;
    if (blockSize > 56) {
        memset (block + blockSize, 0, sizeof (block) - blockSize);
        c_checksum_sha1_transform (state, block);
        blockSize = 0;
    }
    memset (block + blockSize, 0, 56 - blockSize);
    for (index = 0; index < 8; ++index)
        block[63 - index] = (unsigned char)(bitLength >> (index * 8));
    c_checksum_sha1_transform (state, block);
    for (index = 0; index < 5; ++index) {
        digest[index * 4] = (unsigned char)(state[index] >> 24);
        digest[index * 4 + 1] = (unsigned char)(state[index] >> 16);
        digest[index * 4 + 2] = (unsigned char)(state[index] >> 8);
        digest[index * 4 + 3] = (unsigned char)state[index];
    }
    return 0;
}

static uint32_t c_checksum_crc32_update (uint32_t value, const void* data, size_t size)
{
    const unsigned char* input = (const unsigned char*)data;
    size_t               index;

    while (size-- != 0) {
        value ^= *input++;
        for (index = 0; index < 8; ++index)
            value = (value >> 1) ^ ((value & 1) != 0 ? UINT32_C (0xedb88320) : 0);
    }
    return value;
}

int c_checksum_crc32 (const void* data, size_t size, unsigned char* digest)
{
    uint32_t value;

    if ((data == NULL && size != 0) || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    value = ~c_checksum_crc32_update (UINT32_C (0xffffffff), data, size);
    digest[0] = (unsigned char)(value >> 24);
    digest[1] = (unsigned char)(value >> 16);
    digest[2] = (unsigned char)(value >> 8);
    digest[3] = (unsigned char)value;
    return 0;
}

struct _CChecksumSha1
{
    uint32_t      state[5];
    unsigned char block[64];
    uint64_t      bitLength;
    size_t        blockSize;
};

static void c_checksum_sha1_init (CChecksumSha1* context)
{
    static const uint32_t initialState[] = {UINT32_C (0x67452301), UINT32_C (0xefcdab89), UINT32_C (0x98badcfe),
                                            UINT32_C (0x10325476), UINT32_C (0xc3d2e1f0)};

    memcpy (context->state, initialState, sizeof (context->state));
    memset (context->block, 0, sizeof (context->block));
    context->bitLength = 0;
    context->blockSize = 0;
}

static int c_checksum_sha1_update_internal (CChecksumSha1* context, const void* data, size_t size)
{
    const unsigned char* input = (const unsigned char*)data;

    if (size > (UINT64_MAX - context->bitLength) / 8) {
        errno = EOVERFLOW;
        return -1;
    }
    context->bitLength += (uint64_t)size * 8;
    while (size != 0) {
        size_t copySize = sizeof (context->block) - context->blockSize;
        if (copySize > size)
            copySize = size;
        memcpy (context->block + context->blockSize, input, copySize);
        context->blockSize += copySize;
        input += copySize;
        size -= copySize;
        if (context->blockSize == sizeof (context->block)) {
            c_checksum_sha1_transform (context->state, context->block);
            context->blockSize = 0;
        }
    }
    return 0;
}

static void c_checksum_sha1_finish (CChecksumSha1* context, unsigned char* digest)
{
    size_t index;

    context->block[context->blockSize++] = 0x80;
    if (context->blockSize > 56) {
        memset (context->block + context->blockSize, 0, sizeof (context->block) - context->blockSize);
        c_checksum_sha1_transform (context->state, context->block);
        context->blockSize = 0;
    }
    memset (context->block + context->blockSize, 0, 56 - context->blockSize);
    for (index = 0; index < 8; ++index)
        context->block[63 - index] = (unsigned char)(context->bitLength >> (index * 8));
    c_checksum_sha1_transform (context->state, context->block);
    for (index = 0; index < 5; ++index) {
        digest[index * 4] = (unsigned char)(context->state[index] >> 24);
        digest[index * 4 + 1] = (unsigned char)(context->state[index] >> 16);
        digest[index * 4 + 2] = (unsigned char)(context->state[index] >> 8);
        digest[index * 4 + 3] = (unsigned char)context->state[index];
    }
}

CChecksumSha1* c_checksum_sha1_new (void)
{
    CChecksumSha1* context = c_malloc (sizeof (*context));
    if (context == NULL)
        return NULL;
    c_checksum_sha1_init (context);
    return context;
}

int c_checksum_sha1_update (CChecksumSha1* context, const void* data, size_t size)
{
    if (context == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return -1;
    }
    return c_checksum_sha1_update_internal (context, data, size);
}

int c_checksum_sha1_final (const CChecksumSha1* context, unsigned char* digest)
{
    CChecksumSha1 copy;

    if (context == NULL || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    copy = *context;
    c_checksum_sha1_finish (&copy, digest);
    return 0;
}

int c_checksum_sha1_reset (CChecksumSha1* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_checksum_sha1_init (context);
    return 0;
}

CChecksumSha1* c_checksum_sha1_copy (const CChecksumSha1* context)
{
    CChecksumSha1* copy;

    if (context == NULL) {
        errno = EINVAL;
        return NULL;
    }
    copy = c_malloc (sizeof (*copy));
    if (copy != NULL)
        *copy = *context;
    return copy;
}

void c_checksum_sha1_free (CChecksumSha1* context)
{
    if (context != NULL) {
        c_memzero (context, sizeof (*context));
        c_free (context);
    }
}

struct _CChecksum
{
    CChecksumType    type;
    CChecksumSha1    sha1;
    uint32_t         crc32;
    uint32_t         md5State[4];
    unsigned char    md5Block[64];
    uint64_t         md5BitLength;
    size_t           md5BlockSize;
    CChecksumContext sha256;
    uint64_t         sha512State[8];
    unsigned char    sha512Block[128];
    uint64_t         sha512BitLengthLow;
    uint64_t         sha512BitLengthHigh;
    size_t           sha512BlockSize;
};

static void c_checksum_md5_context_init (CChecksum* context);
static int  c_checksum_md5_context_update (CChecksum* context, const void* data, size_t size);
static void c_checksum_md5_context_finish (CChecksum* context, unsigned char* digest);
static void c_checksum_sha512_context_init (CChecksum* context);
static int  c_checksum_sha512_context_update (CChecksum* context, const void* data, size_t size);
static void c_checksum_sha512_context_finish (CChecksum* context, unsigned char* digest);

size_t c_checksum_get_digest_size (CChecksumType type)
{
    switch (type) {
    case C_CHECKSUM_MD5:
        return C_MD5_DIGEST_SIZE;
    case C_CHECKSUM_SHA1:
        return C_SHA1_DIGEST_SIZE;
    case C_CHECKSUM_SHA256:
        return C_SHA256_DIGEST_SIZE;
    case C_CHECKSUM_SHA384:
        return C_SHA384_DIGEST_SIZE;
    case C_CHECKSUM_SHA512:
        return C_SHA512_DIGEST_SIZE;
    case C_CHECKSUM_CRC32:
        return C_CRC32_DIGEST_SIZE;
    default:
        return 0;
    }
}

CChecksum* c_checksum_new (CChecksumType type)
{
    CChecksum* context;

    if (c_checksum_get_digest_size (type) == 0) {
        errno = EINVAL;
        return NULL;
    }
    context = c_malloc (sizeof (*context));
    if (context == NULL)
        return NULL;
    context->type = type;
    c_checksum_sha1_init (&context->sha1);
    context->crc32 = UINT32_C (0xffffffff);
    c_checksum_md5_context_init (context);
    c_checksum_init (&context->sha256);
    c_checksum_sha512_context_init (context);
    return context;
}

int c_checksum_update (CChecksum* context, const void* data, size_t size)
{
    if (context == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (context->type == C_CHECKSUM_CRC32) {
        context->crc32 = c_checksum_crc32_update (context->crc32, data, size);
        return 0;
    }
    if (context->type == C_CHECKSUM_SHA1)
        return c_checksum_sha1_update_internal (&context->sha1, data, size);
    if (context->type == C_CHECKSUM_MD5)
        return c_checksum_md5_context_update (context, data, size);
    if (context->type == C_CHECKSUM_SHA256)
        return c_checksum_sha256_context_update (&context->sha256, data, size);
    if (context->type == C_CHECKSUM_SHA384 || context->type == C_CHECKSUM_SHA512)
        return c_checksum_sha512_context_update (context, data, size);
    errno = EINVAL;
    return -1;
}

int c_checksum_final (const CChecksum* context, unsigned char* digest)
{
    if (context == NULL || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (context->type == C_CHECKSUM_CRC32) {
        uint32_t value = ~context->crc32;
        digest[0] = (unsigned char)(value >> 24);
        digest[1] = (unsigned char)(value >> 16);
        digest[2] = (unsigned char)(value >> 8);
        digest[3] = (unsigned char)value;
        return 0;
    }
    if (context->type == C_CHECKSUM_MD5) {
        CChecksum copy = *context;
        c_checksum_md5_context_finish (&copy, digest);
        return 0;
    }
    if (context->type == C_CHECKSUM_SHA1) {
        CChecksum copy = *context;
        c_checksum_sha1_finish (&copy.sha1, digest);
        return 0;
    }
    if (context->type == C_CHECKSUM_SHA256) {
        CChecksum copy = *context;
        c_checksum_finish (&copy.sha256, digest);
        return 0;
    }
    if (context->type == C_CHECKSUM_SHA384 || context->type == C_CHECKSUM_SHA512) {
        CChecksum copy = *context;
        c_checksum_sha512_context_finish (&copy, digest);
        return 0;
    }
    switch (context->type) {
    case C_CHECKSUM_MD5:
        errno = EINVAL;
        return -1;
    case C_CHECKSUM_SHA1:
        errno = EINVAL;
        return -1;
    case C_CHECKSUM_SHA256:
        errno = EINVAL;
        return -1;
    case C_CHECKSUM_SHA384:
        errno = EINVAL;
        return -1;
    case C_CHECKSUM_SHA512:
        errno = EINVAL;
        return -1;
    case C_CHECKSUM_CRC32:
        errno = EINVAL;
        return -1;
    default:
        errno = EINVAL;
        return -1;
    }
}

int c_checksum_final_hex (const CChecksum* context, char* buffer, size_t capacity, size_t* required)
{
    static const char digits[] = "0123456789abcdef";
    unsigned char     digest[C_SHA512_DIGEST_SIZE];
    size_t            digestSize;
    size_t            index;

    if (context == NULL || required == NULL || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    digestSize = c_checksum_get_digest_size (context->type);
    if (digestSize == 0) {
        errno = EINVAL;
        return -1;
    }
    if (c_checksum_final (context, digest) != 0)
        return -1;
    *required = digestSize * 2;
    if (capacity == 0 || capacity <= *required) {
        if (capacity != 0 && buffer != NULL) {
            size_t copySize = capacity - 1;
            if (copySize > *required)
                copySize = *required;
            for (index = 0; index < copySize; ++index)
                buffer[index] = digits[index % 2 == 0 ? digest[index / 2] >> 4 : digest[index / 2] & 0x0f];
            buffer[copySize] = '\0';
        }
        errno = ERANGE;
        return -1;
    }
    for (index = 0; index < digestSize; ++index) {
        buffer[index * 2] = digits[digest[index] >> 4];
        buffer[index * 2 + 1] = digits[digest[index] & 0x0f];
    }
    buffer[*required] = '\0';
    return 0;
}

int c_checksum_get_string (const CChecksum* context, char** value)
{
    char*  result;
    size_t digestSize;
    size_t required;

    if (context == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    digestSize = c_checksum_get_digest_size (context->type);
    if (digestSize == 0) {
        errno = EINVAL;
        return -1;
    }
    required = digestSize * 2;
    result = c_malloc (required + 1);
    if (result == NULL)
        return -1;
    if (c_checksum_final_hex (context, result, required + 1, &required) != 0) {
        c_free (result);
        return -1;
    }
    *value = result;
    return 0;
}

int c_checksum_reset (CChecksum* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_checksum_sha1_init (&context->sha1);
    context->crc32 = UINT32_C (0xffffffff);
    c_checksum_md5_context_init (context);
    c_checksum_init (&context->sha256);
    c_checksum_sha512_context_init (context);
    return 0;
}

CChecksum* c_checksum_copy (const CChecksum* context)
{
    CChecksum* copy;

    if (context == NULL) {
        errno = EINVAL;
        return NULL;
    }
    copy = c_malloc (sizeof (*copy));
    if (copy == NULL)
        return NULL;
    copy->type = context->type;
    *copy = *context;
    return copy;
}

void c_checksum_free (CChecksum* context)
{
    if (context != NULL) {
        c_memzero (context, sizeof (*context));
        c_free (context);
    }
}

static uint32_t c_checksum_md5_rotate_left (uint32_t value, unsigned int shift)
{
    return (value << shift) | (value >> (32 - shift));
}

static void c_checksum_md5_transform (uint32_t state[4], const unsigned char block[64])
{
    static const uint32_t constants[64] = {
        UINT32_C (0xd76aa478), UINT32_C (0xe8c7b756), UINT32_C (0x242070db), UINT32_C (0xc1bdceee),
        UINT32_C (0xf57c0faf), UINT32_C (0x4787c62a), UINT32_C (0xa8304613), UINT32_C (0xfd469501),
        UINT32_C (0x698098d8), UINT32_C (0x8b44f7af), UINT32_C (0xffff5bb1), UINT32_C (0x895cd7be),
        UINT32_C (0x6b901122), UINT32_C (0xfd987193), UINT32_C (0xa679438e), UINT32_C (0x49b40821),
        UINT32_C (0xf61e2562), UINT32_C (0xc040b340), UINT32_C (0x265e5a51), UINT32_C (0xe9b6c7aa),
        UINT32_C (0xd62f105d), UINT32_C (0x02441453), UINT32_C (0xd8a1e681), UINT32_C (0xe7d3fbc8),
        UINT32_C (0x21e1cde6), UINT32_C (0xc33707d6), UINT32_C (0xf4d50d87), UINT32_C (0x455a14ed),
        UINT32_C (0xa9e3e905), UINT32_C (0xfcefa3f8), UINT32_C (0x676f02d9), UINT32_C (0x8d2a4c8a),
        UINT32_C (0xfffa3942), UINT32_C (0x8771f681), UINT32_C (0x6d9d6122), UINT32_C (0xfde5380c),
        UINT32_C (0xa4beea44), UINT32_C (0x4bdecfa9), UINT32_C (0xf6bb4b60), UINT32_C (0xbebfbc70),
        UINT32_C (0x289b7ec6), UINT32_C (0xeaa127fa), UINT32_C (0xd4ef3085), UINT32_C (0x04881d05),
        UINT32_C (0xd9d4d039), UINT32_C (0xe6db99e5), UINT32_C (0x1fa27cf8), UINT32_C (0xc4ac5665),
        UINT32_C (0xf4292244), UINT32_C (0x432aff97), UINT32_C (0xab9423a7), UINT32_C (0xfc93a039),
        UINT32_C (0x655b59c3), UINT32_C (0x8f0ccc92), UINT32_C (0xffeff47d), UINT32_C (0x85845dd1),
        UINT32_C (0x6fa87e4f), UINT32_C (0xfe2ce6e0), UINT32_C (0xa3014314), UINT32_C (0x4e0811a1),
        UINT32_C (0xf7537e82), UINT32_C (0xbd3af235), UINT32_C (0x2ad7d2bb), UINT32_C (0xeb86d391)};
    static const unsigned int shifts[64] = {7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
                                            5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
                                            4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
                                            6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};
    uint32_t                  words[16];
    uint32_t                  working[4];
    size_t                    index;

    for (index = 0; index < 16; ++index)
        words[index] = (uint32_t)block[index * 4] | ((uint32_t)block[index * 4 + 1] << 8) |
                       ((uint32_t)block[index * 4 + 2] << 16) | ((uint32_t)block[index * 4 + 3] << 24);
    memcpy (working, state, sizeof (working));
    for (index = 0; index < 64; ++index) {
        uint32_t function;
        size_t   wordIndex;
        if (index < 16) {
            function = (working[1] & working[2]) | (~working[1] & working[3]);
            wordIndex = index;
        } else if (index < 32) {
            function = (working[1] & working[3]) | (~working[3] & working[2]);
            wordIndex = (5 * index + 1) % 16;
        } else if (index < 48) {
            function = working[1] ^ working[2] ^ working[3];
            wordIndex = (3 * index + 5) % 16;
        } else {
            function = working[2] ^ (working[1] | ~working[3]);
            wordIndex = (7 * index) % 16;
        }
        function += working[0] + constants[index] + words[wordIndex];
        working[0] = working[3];
        working[3] = working[2];
        working[2] = working[1];
        working[1] += c_checksum_md5_rotate_left (function, shifts[index]);
    }
    for (index = 0; index < 4; ++index)
        state[index] += working[index];
}

static void c_checksum_md5_context_init (CChecksum* context)
{
    static const uint32_t initialState[] = {UINT32_C (0x67452301), UINT32_C (0xefcdab89), UINT32_C (0x98badcfe),
                                            UINT32_C (0x10325476)};

    memcpy (context->md5State, initialState, sizeof (context->md5State));
    memset (context->md5Block, 0, sizeof (context->md5Block));
    context->md5BitLength = 0;
    context->md5BlockSize = 0;
}

static int c_checksum_md5_context_update (CChecksum* context, const void* data, size_t size)
{
    const unsigned char* input = (const unsigned char*)data;

    if (size > (UINT64_MAX - context->md5BitLength) / 8) {
        errno = EOVERFLOW;
        return -1;
    }
    context->md5BitLength += (uint64_t)size * 8;
    while (size != 0) {
        size_t copySize = sizeof (context->md5Block) - context->md5BlockSize;
        if (copySize > size)
            copySize = size;
        memcpy (context->md5Block + context->md5BlockSize, input, copySize);
        context->md5BlockSize += copySize;
        input += copySize;
        size -= copySize;
        if (context->md5BlockSize == sizeof (context->md5Block)) {
            c_checksum_md5_transform (context->md5State, context->md5Block);
            context->md5BlockSize = 0;
        }
    }
    return 0;
}

static void c_checksum_md5_context_finish (CChecksum* context, unsigned char* digest)
{
    size_t index;

    context->md5Block[context->md5BlockSize++] = 0x80;
    if (context->md5BlockSize > 56) {
        memset (context->md5Block + context->md5BlockSize, 0, sizeof (context->md5Block) - context->md5BlockSize);
        c_checksum_md5_transform (context->md5State, context->md5Block);
        context->md5BlockSize = 0;
    }
    memset (context->md5Block + context->md5BlockSize, 0, 56 - context->md5BlockSize);
    for (index = 0; index < 8; ++index)
        context->md5Block[56 + index] = (unsigned char)(context->md5BitLength >> (index * 8));
    c_checksum_md5_transform (context->md5State, context->md5Block);
    for (index = 0; index < 4; ++index) {
        digest[index * 4] = (unsigned char)context->md5State[index];
        digest[index * 4 + 1] = (unsigned char)(context->md5State[index] >> 8);
        digest[index * 4 + 2] = (unsigned char)(context->md5State[index] >> 16);
        digest[index * 4 + 3] = (unsigned char)(context->md5State[index] >> 24);
    }
}

int c_checksum_md5 (const void* data, size_t size, unsigned char* digest)
{
    static const uint32_t initialState[] = {UINT32_C (0x67452301), UINT32_C (0xefcdab89), UINT32_C (0x98badcfe),
                                            UINT32_C (0x10325476)};
    uint32_t              state[4];
    const unsigned char*  input = (const unsigned char*)data;
    unsigned char         block[64];
    uint64_t              bitLength;
    size_t                blockSize;
    size_t                copySize;
    size_t                index;

    if ((data == NULL && size != 0) || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (size > UINT64_MAX / 8) {
        errno = EOVERFLOW;
        return -1;
    }
    memcpy (state, initialState, sizeof (state));
    bitLength = (uint64_t)size * 8;
    blockSize = 0;
    while (size != 0) {
        copySize = sizeof (block) - blockSize;
        if (copySize > size)
            copySize = size;
        memcpy (block + blockSize, input, copySize);
        blockSize += copySize;
        input += copySize;
        size -= copySize;
        if (blockSize == sizeof (block)) {
            c_checksum_md5_transform (state, block);
            blockSize = 0;
        }
    }
    block[blockSize++] = 0x80;
    if (blockSize > 56) {
        memset (block + blockSize, 0, sizeof (block) - blockSize);
        c_checksum_md5_transform (state, block);
        blockSize = 0;
    }
    memset (block + blockSize, 0, 56 - blockSize);
    for (index = 0; index < 8; ++index)
        block[56 + index] = (unsigned char)(bitLength >> (index * 8));
    c_checksum_md5_transform (state, block);
    for (index = 0; index < 4; ++index) {
        digest[index * 4] = (unsigned char)state[index];
        digest[index * 4 + 1] = (unsigned char)(state[index] >> 8);
        digest[index * 4 + 2] = (unsigned char)(state[index] >> 16);
        digest[index * 4 + 3] = (unsigned char)(state[index] >> 24);
    }
    return 0;
}

static const uint64_t gsSha512Constants[80] = {
    UINT64_C (0x428a2f98d728ae22), UINT64_C (0x7137449123ef65cd), UINT64_C (0xb5c0fbcfec4d3b2f),
    UINT64_C (0xe9b5dba58189dbbc), UINT64_C (0x3956c25bf348b538), UINT64_C (0x59f111f1b605d019),
    UINT64_C (0x923f82a4af194f9b), UINT64_C (0xab1c5ed5da6d8118), UINT64_C (0xd807aa98a3030242),
    UINT64_C (0x12835b0145706fbe), UINT64_C (0x243185be4ee4b28c), UINT64_C (0x550c7dc3d5ffb4e2),
    UINT64_C (0x72be5d74f27b896f), UINT64_C (0x80deb1fe3b1696b1), UINT64_C (0x9bdc06a725c71235),
    UINT64_C (0xc19bf174cf692694), UINT64_C (0xe49b69c19ef14ad2), UINT64_C (0xefbe4786384f25e3),
    UINT64_C (0x0fc19dc68b8cd5b5), UINT64_C (0x240ca1cc77ac9c65), UINT64_C (0x2de92c6f592b0275),
    UINT64_C (0x4a7484aa6ea6e483), UINT64_C (0x5cb0a9dcbd41fbd4), UINT64_C (0x76f988da831153b5),
    UINT64_C (0x983e5152ee66dfab), UINT64_C (0xa831c66d2db43210), UINT64_C (0xb00327c898fb213f),
    UINT64_C (0xbf597fc7beef0ee4), UINT64_C (0xc6e00bf33da88fc2), UINT64_C (0xd5a79147930aa725),
    UINT64_C (0x06ca6351e003826f), UINT64_C (0x142929670a0e6e70), UINT64_C (0x27b70a8546d22ffc),
    UINT64_C (0x2e1b21385c26c926), UINT64_C (0x4d2c6dfc5ac42aed), UINT64_C (0x53380d139d95b3df),
    UINT64_C (0x650a73548baf63de), UINT64_C (0x766a0abb3c77b2a8), UINT64_C (0x81c2c92e47edaee6),
    UINT64_C (0x92722c851482353b), UINT64_C (0xa2bfe8a14cf10364), UINT64_C (0xa81a664bbc423001),
    UINT64_C (0xc24b8b70d0f89791), UINT64_C (0xc76c51a30654be30), UINT64_C (0xd192e819d6ef5218),
    UINT64_C (0xd69906245565a910), UINT64_C (0xf40e35855771202a), UINT64_C (0x106aa07032bbd1b8),
    UINT64_C (0x19a4c116b8d2d0c8), UINT64_C (0x1e376c085141ab53), UINT64_C (0x2748774cdf8eeb99),
    UINT64_C (0x34b0bcb5e19b48a8), UINT64_C (0x391c0cb3c5c95a63), UINT64_C (0x4ed8aa4ae3418acb),
    UINT64_C (0x5b9cca4f7763e373), UINT64_C (0x682e6ff3d6b2b8a3), UINT64_C (0x748f82ee5defb2fc),
    UINT64_C (0x78a5636f43172f60), UINT64_C (0x84c87814a1f0ab72), UINT64_C (0x8cc702081a6439ec),
    UINT64_C (0x90befffa23631e28), UINT64_C (0xa4506cebde82bde9), UINT64_C (0xbef9a3f7b2c67915),
    UINT64_C (0xc67178f2e372532b), UINT64_C (0xca273eceea26619c), UINT64_C (0xd186b8c721c0c207),
    UINT64_C (0xeada7dd6cde0eb1e), UINT64_C (0xf57d4f7fee6ed178), UINT64_C (0x06f067aa72176fba),
    UINT64_C (0x0a637dc5a2c898a6), UINT64_C (0x113f9804bef90dae), UINT64_C (0x1b710b35131c471b),
    UINT64_C (0x28db77f523047d84), UINT64_C (0x32caab7b40c72493), UINT64_C (0x3c9ebe0a15c9bebc),
    UINT64_C (0x431d67c49c100d4c), UINT64_C (0x4cc5d4becb3e42b6), UINT64_C (0x597f299cfc657e2a),
    UINT64_C (0x5fcb6fab3ad6faec), UINT64_C (0x6c44198c4a475817)};

static uint64_t c_checksum_sha512_rotate_right (uint64_t value, unsigned int shift)
{
    return (value >> shift) | (value << (64 - shift));
}

static void c_checksum_sha512_transform (uint64_t state[8], const unsigned char block[128])
{
    uint64_t words[80];
    uint64_t working[8];
    size_t   index;

    for (index = 0; index < 16; ++index) {
        words[index] = ((uint64_t)block[index * 8] << 56) | ((uint64_t)block[index * 8 + 1] << 48) |
                       ((uint64_t)block[index * 8 + 2] << 40) | ((uint64_t)block[index * 8 + 3] << 32) |
                       ((uint64_t)block[index * 8 + 4] << 24) | ((uint64_t)block[index * 8 + 5] << 16) |
                       ((uint64_t)block[index * 8 + 6] << 8) | block[index * 8 + 7];
    }
    for (index = 16; index < 80; ++index) {
        uint64_t smallOne = c_checksum_sha512_rotate_right (words[index - 15], 1) ^
                            c_checksum_sha512_rotate_right (words[index - 15], 8) ^ (words[index - 15] >> 7);
        uint64_t smallTwo = c_checksum_sha512_rotate_right (words[index - 2], 19) ^
                            c_checksum_sha512_rotate_right (words[index - 2], 61) ^ (words[index - 2] >> 6);
        words[index] = words[index - 16] + smallOne + words[index - 7] + smallTwo;
    }
    memcpy (working, state, sizeof (working));
    for (index = 0; index < 80; ++index) {
        uint64_t sumOne = c_checksum_sha512_rotate_right (working[4], 14) ^
                          c_checksum_sha512_rotate_right (working[4], 18) ^
                          c_checksum_sha512_rotate_right (working[4], 41);
        uint64_t choice = (working[4] & working[5]) ^ (~working[4] & working[6]);
        uint64_t temporaryOne = working[7] + sumOne + choice + gsSha512Constants[index] + words[index];
        uint64_t sumTwo = c_checksum_sha512_rotate_right (working[0], 28) ^
                          c_checksum_sha512_rotate_right (working[0], 34) ^
                          c_checksum_sha512_rotate_right (working[0], 39);
        uint64_t majority = (working[0] & working[1]) ^ (working[0] & working[2]) ^ (working[1] & working[2]);
        uint64_t temporaryTwo = sumTwo + majority;
        working[7] = working[6];
        working[6] = working[5];
        working[5] = working[4];
        working[4] = working[3] + temporaryOne;
        working[3] = working[2];
        working[2] = working[1];
        working[1] = working[0];
        working[0] = temporaryOne + temporaryTwo;
    }
    for (index = 0; index < 8; ++index)
        state[index] += working[index];
}

static void c_checksum_sha512_context_init (CChecksum* context)
{
    static const uint64_t sha512State[] = {UINT64_C (0x6a09e667f3bcc908), UINT64_C (0xbb67ae8584caa73b),
                                           UINT64_C (0x3c6ef372fe94f82b), UINT64_C (0xa54ff53a5f1d36f1),
                                           UINT64_C (0x510e527fade682d1), UINT64_C (0x9b05688c2b3e6c1f),
                                           UINT64_C (0x1f83d9abfb41bd6b), UINT64_C (0x5be0cd19137e2179)};
    static const uint64_t sha384State[] = {UINT64_C (0xcbbb9d5dc1059ed8), UINT64_C (0x629a292a367cd507),
                                           UINT64_C (0x9159015a3070dd17), UINT64_C (0x152fecd8f70e5939),
                                           UINT64_C (0x67332667ffc00b31), UINT64_C (0x8eb44a8768581511),
                                           UINT64_C (0xdb0c2e0d64f98fa7), UINT64_C (0x47b5481dbefa4fa4)};

    memcpy (context->sha512State, context->type == C_CHECKSUM_SHA384 ? sha384State : sha512State,
            sizeof (context->sha512State));
    memset (context->sha512Block, 0, sizeof (context->sha512Block));
    context->sha512BitLengthLow = 0;
    context->sha512BitLengthHigh = 0;
    context->sha512BlockSize = 0;
}

static int c_checksum_sha512_context_update (CChecksum* context, const void* data, size_t size)
{
    const unsigned char* input = (const unsigned char*)data;
    uint64_t             bitLength;

    if ((uint64_t)size > UINT64_MAX / 8) {
        errno = EOVERFLOW;
        return -1;
    }
    bitLength = (uint64_t)size * 8;
    context->sha512BitLengthHigh += context->sha512BitLengthLow > UINT64_MAX - bitLength;
    context->sha512BitLengthLow += bitLength;
    while (size != 0) {
        size_t copySize = sizeof (context->sha512Block) - context->sha512BlockSize;
        if (copySize > size)
            copySize = size;
        memcpy (context->sha512Block + context->sha512BlockSize, input, copySize);
        context->sha512BlockSize += copySize;
        input += copySize;
        size -= copySize;
        if (context->sha512BlockSize == sizeof (context->sha512Block)) {
            c_checksum_sha512_transform (context->sha512State, context->sha512Block);
            context->sha512BlockSize = 0;
        }
    }
    return 0;
}

static void c_checksum_sha512_context_finish (CChecksum* context, unsigned char* digest)
{
    size_t digestSize = context->type == C_CHECKSUM_SHA384 ? C_SHA384_DIGEST_SIZE : C_SHA512_DIGEST_SIZE;
    size_t index;

    context->sha512Block[context->sha512BlockSize++] = 0x80;
    if (context->sha512BlockSize > 112) {
        memset (context->sha512Block + context->sha512BlockSize, 0,
                sizeof (context->sha512Block) - context->sha512BlockSize);
        c_checksum_sha512_transform (context->sha512State, context->sha512Block);
        context->sha512BlockSize = 0;
    }
    memset (context->sha512Block + context->sha512BlockSize, 0, 112 - context->sha512BlockSize);
    for (index = 0; index < 8; ++index) {
        context->sha512Block[119 - index] = (unsigned char)(context->sha512BitLengthHigh >> (index * 8));
        context->sha512Block[127 - index] = (unsigned char)(context->sha512BitLengthLow >> (index * 8));
    }
    c_checksum_sha512_transform (context->sha512State, context->sha512Block);
    for (index = 0; index < digestSize / 8; ++index) {
        digest[index * 8] = (unsigned char)(context->sha512State[index] >> 56);
        digest[index * 8 + 1] = (unsigned char)(context->sha512State[index] >> 48);
        digest[index * 8 + 2] = (unsigned char)(context->sha512State[index] >> 40);
        digest[index * 8 + 3] = (unsigned char)(context->sha512State[index] >> 32);
        digest[index * 8 + 4] = (unsigned char)(context->sha512State[index] >> 24);
        digest[index * 8 + 5] = (unsigned char)(context->sha512State[index] >> 16);
        digest[index * 8 + 6] = (unsigned char)(context->sha512State[index] >> 8);
        digest[index * 8 + 7] = (unsigned char)context->sha512State[index];
    }
}

static int c_checksum_sha512_digest (const void* data, size_t size, unsigned char* digest,
                                     const uint64_t initialState[8], size_t digestSize)
{
    uint64_t             state[8];
    const unsigned char* input = (const unsigned char*)data;
    unsigned char        block[128];
    uint64_t             bitLengthLow;
    uint64_t             bitLengthHigh;
    size_t               blockSize;
    size_t               copySize;
    size_t               index;

    if ((data == NULL && size != 0) || digest == NULL) {
        errno = EINVAL;
        return -1;
    }
    if ((uint64_t)size > UINT64_MAX / 8) {
        errno = EOVERFLOW;
        return -1;
    }
    memcpy (state, initialState, sizeof (state));
    bitLengthLow = (uint64_t)size * 8;
    bitLengthHigh = 0;
    blockSize = 0;
    while (size != 0) {
        copySize = sizeof (block) - blockSize;
        if (copySize > size)
            copySize = size;
        memcpy (block + blockSize, input, copySize);
        blockSize += copySize;
        input += copySize;
        size -= copySize;
        if (blockSize == sizeof (block)) {
            c_checksum_sha512_transform (state, block);
            blockSize = 0;
        }
    }
    block[blockSize++] = 0x80;
    if (blockSize > 112) {
        memset (block + blockSize, 0, sizeof (block) - blockSize);
        c_checksum_sha512_transform (state, block);
        blockSize = 0;
    }
    memset (block + blockSize, 0, 112 - blockSize);
    for (index = 0; index < 8; ++index) {
        block[119 - index] = (unsigned char)(bitLengthHigh >> (index * 8));
        block[127 - index] = (unsigned char)(bitLengthLow >> (index * 8));
    }
    c_checksum_sha512_transform (state, block);
    for (index = 0; index < digestSize / 8; ++index) {
        digest[index * 8] = (unsigned char)(state[index] >> 56);
        digest[index * 8 + 1] = (unsigned char)(state[index] >> 48);
        digest[index * 8 + 2] = (unsigned char)(state[index] >> 40);
        digest[index * 8 + 3] = (unsigned char)(state[index] >> 32);
        digest[index * 8 + 4] = (unsigned char)(state[index] >> 24);
        digest[index * 8 + 5] = (unsigned char)(state[index] >> 16);
        digest[index * 8 + 6] = (unsigned char)(state[index] >> 8);
        digest[index * 8 + 7] = (unsigned char)state[index];
    }
    return 0;
}

int c_checksum_sha512 (const void* data, size_t size, unsigned char* digest)
{
    static const uint64_t initialState[] = {UINT64_C (0x6a09e667f3bcc908), UINT64_C (0xbb67ae8584caa73b),
                                            UINT64_C (0x3c6ef372fe94f82b), UINT64_C (0xa54ff53a5f1d36f1),
                                            UINT64_C (0x510e527fade682d1), UINT64_C (0x9b05688c2b3e6c1f),
                                            UINT64_C (0x1f83d9abfb41bd6b), UINT64_C (0x5be0cd19137e2179)};
    return c_checksum_sha512_digest (data, size, digest, initialState, C_SHA512_DIGEST_SIZE);
}

int c_checksum_sha384 (const void* data, size_t size, unsigned char* digest)
{
    static const uint64_t initialState[] = {UINT64_C (0xcbbb9d5dc1059ed8), UINT64_C (0x629a292a367cd507),
                                            UINT64_C (0x9159015a3070dd17), UINT64_C (0x152fecd8f70e5939),
                                            UINT64_C (0x67332667ffc00b31), UINT64_C (0x8eb44a8768581511),
                                            UINT64_C (0xdb0c2e0d64f98fa7), UINT64_C (0x47b5481dbefa4fa4)};
    return c_checksum_sha512_digest (data, size, digest, initialState, C_SHA384_DIGEST_SIZE);
}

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

static int c_checksum_sha256_context_update (CChecksumContext* context, const void* data, size_t size)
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
    if (c_checksum_sha256_context_update (&context->inner, innerPad, sizeof (innerPad)) != 0) {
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
    return c_checksum_sha256_context_update (&context->inner, data, size);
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
    if (c_checksum_sha256_context_update (&outer, context->outerPad, sizeof (context->outerPad)) != 0 ||
        c_checksum_sha256_context_update (&outer, innerDigest, sizeof (innerDigest)) != 0)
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
    return c_checksum_sha256_context_update (&context->inner, innerPad, sizeof (innerPad));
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
    if (c_checksum_sha256_context_update (&context, data, size) != 0) {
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
    if (c_checksum_sha256_context_update (&context, innerPad, sizeof (innerPad)) != 0 ||
        c_checksum_sha256_context_update (&context, data, size) != 0) {
        return -1;
    }
    c_checksum_finish (&context, innerDigest);
    c_checksum_init (&context);
    if (c_checksum_sha256_context_update (&context, outerPad, sizeof (outerPad)) != 0 ||
        c_checksum_sha256_context_update (&context, innerDigest, sizeof (innerDigest)) != 0) {
        return -1;
    }
    c_checksum_finish (&context, digest);
    return 0;
}
