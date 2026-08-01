#include <clib/dataset.h>

static void destroy_data (void* data)
{
    (void)data;
}

static void foreach_data (CQuark key, void* data, void* userData)
{
    (void)key;
    (void)data;
    (void)userData;
}

int main (void)
{
    int    value = 0;
    CQuark key = c_quark_from_static_string ("header-dataset");

    c_dataset_set_data_full (&value, key, &value, destroy_data);
    c_dataset_set_data (&value, key, &value);
    (void)c_dataset_get_data (&value, key);
    c_dataset_foreach (&value, foreach_data, NULL);
    c_dataset_remove_data (&value, key);
    c_dataset_destroy (&value);
    return 0;
}
