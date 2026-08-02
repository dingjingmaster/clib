#ifndef CLIB_INTERNAL_PORTABILITY_TLS_H
#define CLIB_INTERNAL_PORTABILITY_TLS_H

#if defined(_MSC_VER)
#define C_INTERNAL_THREAD_LOCAL __declspec (thread)
#elif defined(__GNUC__) || defined(__clang__)
#define C_INTERNAL_THREAD_LOCAL __thread
#else
#error "clib requires compiler thread-local storage support"
#endif

#endif
