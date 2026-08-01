#include <clib/dataset.h>

#include <assert.h>
#include <errno.h>

static const void* gLocation;
static CQuark      gReentrantKey;
static int         gDestroyCount;
static int         gReentrantData;
static const void* gForeachLocation;
static CQuark      gForeachRemoveKey;

static void destroy_data (void* data)
{
    ++gDestroyCount;
    if (data != NULL && gReentrantKey != C_QUARK_INVALID) {
        assert (c_dataset_set_data (gLocation, gReentrantKey, &gReentrantData) == 0);
        gReentrantKey = C_QUARK_INVALID;
    }
}

static void count_data (CQuark key, void* data, void* userData)
{
    size_t* count = (size_t*)userData;

    assert (key != C_QUARK_INVALID);
    assert (data != NULL);
    ++*count;
}

static void remove_during_foreach (CQuark key, void* data, void* userData)
{
    size_t* count = (size_t*)userData;

    (void)key;
    (void)data;
    ++*count;
    if (*count == 1) {
        assert (c_dataset_remove_data (gForeachLocation, gForeachRemoveKey) == 0);
    }
}

static void test_invalid_arguments (void)
{
    int    value = 0;
    CQuark key = c_quark_from_static_string ("dataset-invalid");

    errno = 0;
    assert (c_dataset_get_data (NULL, key) == NULL);
    assert (errno == EINVAL);
    errno = 0;
    assert (c_dataset_set_data (&value, C_QUARK_INVALID, &value) == -1);
    assert (errno == EINVAL);
    errno = 0;
    assert (c_dataset_foreach (&value, NULL, NULL) == -1);
    assert (errno == EINVAL);
}

static void test_lifecycle_and_reentrancy (void)
{
    int    value = 0;
    int    first = 1;
    int    second = 2;
    CQuark key = c_quark_from_static_string ("dataset-lifecycle");
    CQuark reentrantKey = c_quark_from_static_string ("dataset-reentrant");

    gLocation = &value;
    gDestroyCount = 0;
    gReentrantKey = reentrantKey;
    assert (c_dataset_set_data_full (&value, key, &first, destroy_data) == 0);
    assert (c_dataset_set_data_full (&value, key, &second, destroy_data) == 0);
    assert (gDestroyCount == 1);
    assert (c_dataset_get_data (&value, reentrantKey) == &gReentrantData);
    assert (c_dataset_remove_data (&value, key) == 0);
    assert (gDestroyCount == 2);
    assert (c_dataset_destroy (&value) == 0);
    assert (gDestroyCount == 2);
    gReentrantKey = C_QUARK_INVALID;
}

static void test_foreach_snapshot (void)
{
    int    value = 0;
    int    first = 1;
    int    second = 2;
    size_t count = 0;
    size_t reentrantCount = 0;
    CQuark firstKey = c_quark_from_static_string ("dataset-first");
    CQuark secondKey = c_quark_from_static_string ("dataset-second");

    assert (c_dataset_set_data (&value, firstKey, &first) == 0);
    assert (c_dataset_set_data (&value, secondKey, &second) == 0);
    assert (c_dataset_foreach (&value, count_data, &count) == 0);
    assert (count == 2);
    gForeachLocation = &value;
    gForeachRemoveKey = firstKey;
    assert (c_dataset_foreach (&value, remove_during_foreach, &reentrantCount) == 0);
    assert (reentrantCount == 2);
    assert (c_dataset_get_data (&value, firstKey) == NULL);
    assert (c_dataset_destroy (&value) == 0);
}

int main (void)
{
    int    value = 0;
    int    data = 1;
    CQuark key = c_quark_from_static_string ("dataset-test");

    assert (c_dataset_get_data (&value, key) == NULL);
    assert (c_dataset_set_data (&value, key, &data) == 0);
    assert (c_dataset_get_data (&value, key) == &data);
    assert (c_dataset_remove_data (&value, key) == 0);
    assert (c_dataset_get_data (&value, key) == NULL);
    assert (c_dataset_destroy (&value) == 0);
    test_invalid_arguments ();
    test_lifecycle_and_reentrancy ();
    test_foreach_snapshot ();
    return 0;
}
