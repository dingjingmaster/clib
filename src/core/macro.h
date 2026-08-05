#ifndef CLIB_MACRO_H
#define CLIB_MACRO_H

#include <stddef.h>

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
#define C_CONSTRUCTOR __attribute__ ((constructor))
#define C_DESTRUCTOR __attribute__ ((destructor))
#else
#define C_PRINTF(formatIndex, firstArgument)
#define C_CONSTRUCTOR
#define C_DESTRUCTOR
#endif

#if !(defined(C_STMT_START) && defined(C_STMT_END))
#define C_STMT_START do

#if defined(_MSC_VER) && (_MSC_VER >= 1500)
#define C_STMT_END __pragma (warning (push)) __pragma (warning (disable : 4127)) while (0) __pragma (warning (pop))
#else
#define C_STMT_END while (0)
#endif
#endif

#ifndef C_HEX_DIGIT
#define C_HEX_DIGIT(value) ((value) < 10 ? (value) + '0' : (value) - 10 + 'A')
#endif

#ifndef C_N_ELEMENTS
#define C_N_ELEMENTS(array) (sizeof (array) / sizeof ((array)[0]))
#endif

#ifndef C_ASCII_IS_UPPER
#define C_ASCII_IS_UPPER(c) ((c) >= 'A' && (c) <= 'Z')
#endif

#ifndef C_ASCII_IS_LOWER
#define C_ASCII_IS_LOWER(c) ((c) >= 'a' && (c) <= 'z')
#endif

#ifndef C_ASCII_IS_ALPHA
#define C_ASCII_IS_ALPHA(c) (C_ASCII_IS_UPPER (c) || C_ASCII_IS_LOWER (c))
#endif

#ifndef C_ASCII_TO_UPPER
#define C_ASCII_TO_UPPER(c) (C_ASCII_IS_LOWER (c) ? (c) - 'a' + 'A' : (c))
#endif

#ifndef C_ASCII_TO_LOWER
#define C_ASCII_TO_LOWER(c) (C_ASCII_IS_UPPER (c) ? (c) - 'A' + 'a' : (c))
#endif

#ifndef C_ASCII_IS_SPACE
#define C_ASCII_IS_SPACE(c) ((c) == ' ' || (c) == '\f' || (c) == '\n' || (c) == '\r' || (c) == '\t' || (c) == '\v')
#endif

#ifndef C_BREAK_IF_OK
#define C_BREAK_IF_OK(condition)                                                                                       \
    if (condition) {                                                                                                   \
        break;                                                                                                         \
    } else                                                                                                             \
        ((void)0)
#endif

#ifndef C_BREAK_IF_FAIL
#define C_BREAK_IF_FAIL(condition)                                                                                     \
    if (!(condition)) {                                                                                                \
        break;                                                                                                         \
    } else                                                                                                             \
        ((void)0)
#endif

#ifndef C_BREAK_IF_NULL
#define C_BREAK_IF_NULL(value)                                                                                         \
    if ((value) == NULL) {                                                                                             \
        break;                                                                                                         \
    } else                                                                                                             \
        ((void)0)
#endif

#ifndef C_BREAK_VAL_IF_OK
#define C_BREAK_VAL_IF_OK(condition, key, value)                                                                       \
    if (condition) {                                                                                                   \
        (key) = (value);                                                                                               \
        break;                                                                                                         \
    } else                                                                                                             \
        ((void)0)
#endif

#ifndef C_BREAK_VAL_IF_FAIL
#define C_BREAK_VAL_IF_FAIL(condition, key, value)                                                                     \
    if (!(condition)) {                                                                                                \
        (key) = (value);                                                                                               \
        break;                                                                                                         \
    } else                                                                                                             \
        ((void)0)
#endif

#ifndef C_BREAK_VAL_IF_NULL
#define C_BREAK_VAL_IF_NULL(value, key, result)                                                                        \
    if ((value) == NULL) {                                                                                             \
        (key) = (result);                                                                                              \
        break;                                                                                                         \
    } else                                                                                                             \
        ((void)0)
#endif

#ifndef C_RETURN_IF_OK
#define C_RETURN_IF_OK(condition)                                                                                      \
    C_STMT_START                                                                                                       \
    {                                                                                                                  \
        if (condition) {                                                                                               \
            return;                                                                                                    \
        }                                                                                                              \
    }                                                                                                                  \
    C_STMT_END
#endif

#ifndef C_RETURN_IF_FAIL
#define C_RETURN_IF_FAIL(condition)                                                                                    \
    C_STMT_START                                                                                                       \
    {                                                                                                                  \
        if (!(condition)) {                                                                                            \
            return;                                                                                                    \
        }                                                                                                              \
    }                                                                                                                  \
    C_STMT_END
#endif

#ifndef C_RETURN_VAL_IF_OK
#define C_RETURN_VAL_IF_OK(condition, value)                                                                           \
    C_STMT_START                                                                                                       \
    {                                                                                                                  \
        if (condition) {                                                                                               \
            return (value);                                                                                            \
        }                                                                                                              \
    }                                                                                                                  \
    C_STMT_END
#endif

#ifndef C_RETURN_VAL_IF_FAIL
#define C_RETURN_VAL_IF_FAIL(condition, value)                                                                         \
    C_STMT_START                                                                                                       \
    {                                                                                                                  \
        if (!(condition)) {                                                                                            \
            return (value);                                                                                            \
        }                                                                                                              \
    }                                                                                                                  \
    C_STMT_END
#endif

#endif
