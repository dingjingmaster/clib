#include <clib/source.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    errno = 0;
    assert (!c_source_set_name_by_id (0, "source") && errno == EINVAL);
    errno = 0;
    assert (!c_source_is_destroyed (NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_source_clear_ready_time (NULL) && errno == EINVAL);
    errno = 0;
    assert (c_timeout_add_once (0, NULL, NULL) == 0 && errno == EINVAL);
    errno = 0;
    assert (c_timeout_add_seconds_full (0, 0, NULL, NULL, NULL, NULL) == 0 && errno == EINVAL);
    errno = 0;
    assert (c_timeout_add_seconds_once (0, NULL, NULL) == 0 && errno == EINVAL);
    return 0;
}
