#include <clib/version.h>

#define C_STRINGIFY_RAW(value) #value
#define C_STRINGIFY(value) C_STRINGIFY_RAW(value)

static const char c_version_text[] =
    C_STRINGIFY(C_BUILD_VERSION_MAJOR) "."
    C_STRINGIFY(C_BUILD_VERSION_MINOR) "."
    C_STRINGIFY(C_BUILD_VERSION_PATCH);

uint32_t c_version_major(void)
{
    return (uint32_t) C_BUILD_VERSION_MAJOR;
}

uint32_t c_version_minor(void)
{
    return (uint32_t) C_BUILD_VERSION_MINOR;
}

uint32_t c_version_patch(void)
{
    return (uint32_t) C_BUILD_VERSION_PATCH;
}

const char *c_version_string(void)
{
    return c_version_text;
}
