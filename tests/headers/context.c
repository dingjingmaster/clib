#include <clib/context.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    errno = 0;
    assert (!c_context_source_register_full_many (NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    assert (errno == EINVAL);
    errno = 0;
    assert (!c_context_source_register_full_many_priority (NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    assert (errno == EINVAL);
    return 0;
}
