#include <clib/dataset.h>

#include <stdio.h>

static void print_data (CQuark key, void* data, void* userData)
{
    (void)userData;
    printf ("%s=%s\n", c_quark_to_string (key), (const char*)data);
}

static void destroy_data (void* data)
{
    (void)data;
}

int main (void)
{
    static const char location = 0;
    CQuark            key = c_quark_from_static_string ("message");

    if (key == C_QUARK_INVALID || c_dataset_set_data_full (&location, key, (void*)"hello", destroy_data) != 0 ||
        c_dataset_foreach (&location, print_data, NULL) != 0) {
        c_dataset_destroy (&location);
        return 1;
    }
    c_dataset_destroy (&location);
    return 0;
}
