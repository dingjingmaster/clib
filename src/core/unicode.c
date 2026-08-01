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

bool c_unicode_is_format (uint32_t codePoint)
{
    return codePoint == 0x00ad || (codePoint >= 0x0600 && codePoint <= 0x0605) || codePoint == 0x061c ||
           codePoint == 0x06dd || codePoint == 0x070f || (codePoint >= 0x0890 && codePoint <= 0x0891) ||
           codePoint == 0x08e2 || codePoint == 0x180e || (codePoint >= 0x200b && codePoint <= 0x200f) ||
           (codePoint >= 0x202a && codePoint <= 0x202e) || (codePoint >= 0x2060 && codePoint <= 0x2064) ||
           (codePoint >= 0x2066 && codePoint <= 0x206f) || codePoint == 0xfeff ||
           (codePoint >= 0xfff9 && codePoint <= 0xfffb) || codePoint == 0xe0001 ||
           (codePoint >= 0xe0020 && codePoint <= 0xe007f) || (codePoint >= 0xe0100 && codePoint <= 0xe01ef);
}

bool c_unicode_is_private_use (uint32_t codePoint)
{
    return (codePoint >= 0xe000 && codePoint <= 0xf8ff) || (codePoint >= 0xf0000 && codePoint <= 0xffffd) ||
           (codePoint >= 0x100000 && codePoint <= 0x10fffd);
}
