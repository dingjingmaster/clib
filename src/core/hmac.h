#ifndef CLIB_HMAC_H
#define CLIB_HMAC_H

#include <clib/checksum.h>
#include <clib/macro.h>

C_BEGIN_EXTERN_C

typedef CChecksumHmac CHmac;

C_API CHmac* c_hmac_new (const void* key, size_t keySize);
C_API int    c_hmac_update (CHmac* context, const void* data, size_t size);
C_API int    c_hmac_final (const CHmac* context, unsigned char* digest);
C_API int    c_hmac_reset (CHmac* context);
C_API CHmac* c_hmac_copy (const CHmac* context);
C_API void   c_hmac_free (CHmac* context);

C_END_EXTERN_C

#endif
