#ifndef CLIB_THREAD_POOL_H
#define CLIB_THREAD_POOL_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CThreadPool CThreadPool;
/* NOLINTEND(bugprone-reserved-identifier). */

typedef void (*CThreadPoolFunc) (void* task, void* userData);

C_API CThreadPool* c_thread_pool_new (size_t threadCount, CThreadPoolFunc func, void* userData);
C_API int          c_thread_pool_push (CThreadPool* pool, void* task);
C_API bool         c_thread_pool_close (CThreadPool* pool);
C_API bool         c_thread_pool_join (CThreadPool* pool);
C_API bool         c_thread_pool_free (CThreadPool* pool);

C_END_EXTERN_C

#endif
