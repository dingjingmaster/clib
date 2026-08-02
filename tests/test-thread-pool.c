#include <clib/spin-lock.h>
#include <clib/thread-pool.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>

typedef struct
{
    CSpinLock lock;
    uint32_t  count;
} Counter;

static void count_task (void* task, void* userData)
{
    Counter* counter = (Counter*)userData;
    (void)task;
    c_spin_lock_lock (&counter->lock);
    ++counter->count;
    c_spin_lock_unlock (&counter->lock);
}

int main (void)
{
    CThreadPool* pool;
    Counter      counter = {0};
    uint32_t     tasks[100];
    uint32_t     index;

    c_spin_lock_init (&counter.lock);
    pool = c_thread_pool_new (2, count_task, &counter);
    assert (pool != NULL);
    assert (!c_thread_pool_free (pool));
    for (index = 0; index < 100; ++index) {
        tasks[index] = index;
        assert (c_thread_pool_push (pool, &tasks[index]) == 0);
    }
    assert (c_thread_pool_close (pool));
    assert (!c_thread_pool_close (pool));
    errno = 0;
    assert (c_thread_pool_push (pool, NULL) == -1);
    assert (errno == EPIPE);
    assert (c_thread_pool_join (pool));
    assert (counter.count == 100);
    assert (!c_thread_pool_join (pool));
    assert (c_thread_pool_free (pool));
    return 0;
}
