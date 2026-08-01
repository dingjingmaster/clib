#include "unicode.h"

bool c_unicode_is_scalar (uint32_t codePoint)
{
    return codePoint <= 0x10ffff && (codePoint < 0xd800 || codePoint > 0xdfff);
}

bool c_unicode_is_noncharacter (uint32_t codePoint)
{
    return (codePoint >= 0xfdd0 && codePoint <= 0xfdef) || (codePoint & 0xffff) >= 0xfffe;
}

bool c_unicode_is_whitespace (uint32_t codePoint)
{
    return (codePoint >= 0x0009 && codePoint <= 0x000d) || codePoint == 0x0020 || codePoint == 0x0085 ||
           codePoint == 0x00a0 || codePoint == 0x1680 || (codePoint >= 0x2000 && codePoint <= 0x200a) ||
           codePoint == 0x2028 || codePoint == 0x2029 || codePoint == 0x202f || codePoint == 0x205f ||
           codePoint == 0x3000;
}

bool c_unicode_is_control (uint32_t codePoint)
{
    return codePoint <= 0x001f || (codePoint >= 0x007f && codePoint <= 0x009f);
}
