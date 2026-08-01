#include <clib/dataset.h>

#include <assert.h>
#include <pthread.h>
#include <stdio.h>

enum
{
    THREAD_COUNT = 4,
    ITERATION_COUNT = 1000
};

typedef struct
{
    int        value;
    CQuark     key;
    const int* location;
} ThreadData;

static void* worker (void* userData)
{
    ThreadData* data = (ThreadData*)userData;
    int         index;

    for (index = 0; index < ITERATION_COUNT; ++index) {
        assert (c_dataset_set_data (data->location, data->key, &data->value) == 0);
        assert (c_dataset_get_data (data->location, data->key) == &data->value);
        assert (c_dataset_remove_data (data->location, data->key) == 0);
    }
    return NULL;
}

int main (void)
{
    static const int location = 0;
    pthread_t        threads[THREAD_COUNT];
    ThreadData       data[THREAD_COUNT];
    int              index;

    for (index = 0; index < THREAD_COUNT; ++index) {
        char keyText[32];
        (void)snprintf (keyText, sizeof (keyText), "dataset-thread-%d", index);
        data[index].value = index;
        data[index].key = c_quark_from_string (keyText);
        data[index].location = &location;
        assert (data[index].key != C_QUARK_INVALID);
        assert (pthread_create (&threads[index], NULL, worker, &data[index]) == 0);
    }
    for (index = 0; index < THREAD_COUNT; ++index) {
        assert (pthread_join (threads[index], NULL) == 0);
    }
    assert (c_dataset_destroy (&location) == 0);
    return 0;
}
