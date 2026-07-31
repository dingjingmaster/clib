#include <clib/clib.h>

#include <cstdlib>

int main ()
{
    void* data = c_malloc (16);
    if (data == nullptr) {
        return 1;
    }
    std::free (data);
    return c_version_major () == C_VERSION_MAJOR ? 0 : 2;
}
