#ifndef CLIB_INTERNAL_PORTABILITY_CPU_H
#define CLIB_INTERNAL_PORTABILITY_CPU_H

#if defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64) || defined(_M_ARM) || defined(_M_ARM64))
#include <intrin.h>
#endif

static inline void c_internal_cpu_relax (void)
{
#if defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64) || defined(_M_ARM) || defined(_M_ARM64))
    _mm_pause ();
#elif (defined(__i386__) || defined(__x86_64__)) && (defined(__GNUC__) || defined(__clang__))
    __asm__ __volatile__ ("pause");
#elif defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
    __asm__ __volatile__ ("yield");
#else
    /* Keep a portable no-op fallback for platforms without a pause hint. */
#endif
}

#endif
