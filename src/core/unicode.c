#include "unicode.h"

bool c_unicode_is_scalar (uint32_t codePoint)
{
    return codePoint <= 0x10ffff && (codePoint < 0xd800 || codePoint > 0xdfff);
}

bool c_unicode_is_noncharacter (uint32_t codePoint)
{
    return (codePoint >= 0xfdd0 && codePoint <= 0xfdef) || (codePoint & 0xffff) >= 0xfffe;
}
