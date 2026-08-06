#include <clib/source.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    errno = 0;
    assert (!c_source_set_name_by_id (0, "source") && errno == EINVAL);
    return 0;
}
