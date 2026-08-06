#include <clib/utils.h>

#include <assert.h>

int main (void)
{
    assert (c_get_user_data_dir (NULL) == -1);
    assert (c_get_user_config_dir (NULL) == -1);
    assert (c_get_user_cache_dir (NULL) == -1);
    assert (c_get_user_runtime_dir (NULL) == -1);
    assert (c_get_user_state_dir (NULL) == -1);
    assert (c_get_system_data_dirs (NULL, NULL) == -1);
    assert (c_get_system_config_dirs (NULL, NULL) == -1);
    assert (c_get_os_info ("NAME", NULL) == -1);
    assert (c_get_user_special_dir ("DESKTOP", NULL) == -1);
    return 0;
}
