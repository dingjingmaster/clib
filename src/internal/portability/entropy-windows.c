#include "entropy.h"

#include <windows.h>

#include <bcrypt.h>

#include <errno.h>
#include <stdint.h>

int c_portability_random_bytes (void* buffer, size_t size)
{
    NTSTATUS status;

    if (buffer == NULL && size != 0) {
        errno = EINVAL;
        return -1;
    }
    if (size == 0)
        return 0;
    if (size > UINT32_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    status = BCryptGenRandom (NULL, (PUCHAR)buffer, (ULONG)size, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (status != 0)
        errno = EIO;
    return status == 0 ? 0 : -1;
}
