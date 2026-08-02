#include <clib/mutex.h>

int main (void)
{
    CMutex mutex = {0};
    return c_mutex_init (&mutex) ? (c_mutex_clear (&mutex), 0) : 1;
}
