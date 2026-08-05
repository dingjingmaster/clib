#include <clib/plural.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    size_t index;
    assert (c_plural_index (c_string_view_from_cstr ("en_US"), 1, &index) == 0 && index == 0);
    assert (c_plural_index (c_string_view_from_cstr ("fr"), 0, &index) == 0 && index == 0);
    assert (c_plural_index (c_string_view_from_cstr ("ru"), 22, &index) == 0 && index == 1);
    assert (c_plural_index (c_string_view_from_cstr ("ru"), 11, &index) == 0 && index == 2);
    assert (c_plural_index (c_string_view_from_cstr ("pl"), 1, &index) == 0 && index == 0);
    assert (c_plural_index (c_string_view_from_cstr ("ja"), 99, &index) == 0 && index == 0);
    {
        CStringView invalid = {NULL, 1};

        index = 23;
        errno = 0;
        assert (c_plural_index (invalid, 1, &index) == -1 && errno == EINVAL && index == 23);
    }
    errno = 0;
    assert (c_plural_index (c_string_view_from_cstr ("en"), 1, NULL) == -1 && errno == EINVAL);
    return 0;
}
