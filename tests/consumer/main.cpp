#include <clib/clib.h>

#include <cstdlib>
#include <cstring>

int main ()
{
    void* data = c_malloc (16);

    if (data == nullptr) {
        return 1;
    }
    std::free (data);
    return std::strcmp (c_version_string (), C_VERSION_STRING) == 0 ? 0 : 2;
}
