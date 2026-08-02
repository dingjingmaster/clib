#include <clib/rw-lock.h>

int main (void)
{
    CRWLock lock = {0};
    return c_rw_lock_init (&lock) ? (c_rw_lock_clear (&lock), 0) : 1;
}
