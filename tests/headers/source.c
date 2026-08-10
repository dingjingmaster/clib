#include <clib/source.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    CSource*                   source;
    CSourceCallbackSourceFuncs callbackFuncs = {0};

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
    errno = 0;
    assert (c_source_new_timeout_ns (NULL, 0, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_timeout_ns_default (0, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (!c_source_get_time_ns (NULL, NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_idle_remove_by_data (NULL) && errno == EINVAL);
    errno = 0;
    assert (c_child_watch_add_full (0, NULL, NULL, NULL, NULL, NULL) == 0 && errno == EINVAL);
    errno = 0;
    assert (c_child_watch_add (NULL, NULL, NULL) == 0 && errno == EINVAL);
    errno = 0;
    assert (c_source_dup_context (NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (!c_source_set_callback_indirect (NULL, NULL, NULL) && errno == EINVAL);
    errno = 0;
    assert (c_source_new_callback (NULL, &callbackFuncs, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_attach_to_context (NULL, NULL) == 0 && errno == EINVAL);
    source = c_idle_source_new ();
    assert (source != NULL);
    assert (c_source_destroy (source));
    source = c_timeout_source_new (0);
    assert (source != NULL);
    assert (c_source_destroy (source));
    source = c_timeout_source_new_ns (0);
    assert (source != NULL);
    assert (c_source_destroy (source));
    source = c_timeout_source_new_seconds (0);
    assert (source != NULL);
    assert (c_source_destroy (source));
    return 0;
}
