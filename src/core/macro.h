#ifndef CLIB_MACRO_H
#define CLIB_MACRO_H

#ifdef __cplusplus
#define C_BEGIN_EXTERN_C extern "C" {
#define C_END_EXTERN_C }
#else
#define C_BEGIN_EXTERN_C
#define C_END_EXTERN_C
#endif

#if defined(CLIB_STATIC)
#define C_API
#elif defined(_WIN32) || defined(__CYGWIN__)
#if defined(CLIB_BUILD_SHARED)
#define C_API __declspec (dllexport)
#else
#define C_API __declspec (dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define C_API __attribute__ ((visibility ("default")))
#else
#define C_API
#endif

#if defined(__GNUC__) || defined(__clang__)
#define C_PRINTF(formatIndex, firstArgument) __attribute__ ((format (printf, formatIndex, firstArgument)))
#else
#define C_PRINTF(formatIndex, firstArgument)
#endif

#endif
