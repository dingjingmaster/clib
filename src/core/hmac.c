#include "hmac.h"

CHmac* c_hmac_new (const void* key, size_t keySize)
{
    return c_checksum_hmac_new (key, keySize);
}

int c_hmac_update (CHmac* context, const void* data, size_t size)
{
    return c_checksum_hmac_update (context, data, size);
}

int c_hmac_final (const CHmac* context, unsigned char* digest)
{
    return c_checksum_hmac_final (context, digest);
}

int c_hmac_reset (CHmac* context)
{
    return c_checksum_hmac_reset (context);
}

CHmac* c_hmac_copy (const CHmac* context)
{
    return c_checksum_hmac_copy (context);
}

void c_hmac_free (CHmac* context)
{
    c_checksum_hmac_free (context);
}
