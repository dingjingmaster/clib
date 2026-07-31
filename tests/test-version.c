#include <clib/clib.h>

#include <stdint.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

int main (void)
{
    CHECK (c_version_major () == (uint32_t)C_VERSION_MAJOR);
    CHECK (c_version_minor () == (uint32_t)C_VERSION_MINOR);
    CHECK (c_version_patch () == (uint32_t)C_VERSION_PATCH);
    CHECK (strcmp (c_version_string (), C_VERSION_STRING) == 0);
    return 0;
}
