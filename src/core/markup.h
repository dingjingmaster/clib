#ifndef CLIB_MARKUP_H
#define CLIB_MARKUP_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_MARKUP_ERROR_INVALID_UTF8 = 1,
    C_MARKUP_ERROR_PARSE,
    C_MARKUP_ERROR_UNEXPECTED_EOF,
    C_MARKUP_ERROR_MISMATCHED_ELEMENT
} CMarkupError;

typedef void (*CMarkupStartFunc) (CStringView element, const CStringView* names, const CStringView* values,
                                  size_t count, void* userData);
typedef void (*CMarkupEndFunc) (CStringView element, void* userData);
typedef void (*CMarkupTextFunc) (CStringView text, void* userData);
typedef void (*CMarkupPassthroughFunc) (CStringView text, void* userData);

typedef struct _CMarkupParser CMarkupParser;
struct _CMarkupParser
{
    CMarkupStartFunc       startElement;
    CMarkupEndFunc         endElement;
    CMarkupTextFunc        text;
    CMarkupPassthroughFunc passthrough;
};

C_API int c_markup_parse (CStringView input, const CMarkupParser* parser, void* userData, size_t* errorOffset);
C_API int c_markup_escape_text (CStringView text, char* buffer, size_t capacity, size_t* required);

C_END_EXTERN_C

#endif
