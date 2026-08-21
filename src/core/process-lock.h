#ifndef CLIB_PROCESS_LOCK_H
#define CLIB_PROCESS_LOCK_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef struct _CProcessLock CProcessLock;

C_API CProcessLock* c_process_lock_acquire (const char* path);
C_API bool          c_process_lock_is_acquired (const CProcessLock* lock);
C_API int           c_process_lock_get_fd (const CProcessLock* lock);
C_API const char*   c_process_lock_get_path (const CProcessLock* lock);
C_API void          c_process_lock_release (CProcessLock* lock);

C_END_EXTERN_C

#endif
