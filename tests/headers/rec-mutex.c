#include <clib/rec-mutex.h>

int main (void)
{
    CRecMutex mutex = {0};
    return c_rec_mutex_init (&mutex) ? (c_rec_mutex_clear (&mutex), 0) : 1;
}
