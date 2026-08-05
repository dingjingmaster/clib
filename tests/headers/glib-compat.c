#include <clib/glib-compat.h>

int main (void)
{
    gchar* values[] = {(gchar*)"alpha", (gchar*)"beta", NULL};
    gchar* copy = g_strdup ("value");
    gchar* joined;
    gchar* path;
    gchar* basename;
    gboolean ok;

    if (copy == NULL)
        return 1;
    ok = g_str_has_prefix (copy, "val") && g_str_is_ascii (copy);
    g_free (copy);
    if (!ok)
        return 2;
    joined = g_strjoinv (":", (const char* const*)values);
    if (joined == NULL)
        return 3;
    ok = g_strv_contains ((const char* const*)values, "beta") && g_strv_length ((const char* const*)values) == 2;
    g_free (joined);
    if (!ok)
        return 4;
    path = g_build_filename ("alpha", "beta", NULL);
    if (path == NULL)
        return 5;
    basename = g_path_get_basename (path);
    ok = basename != NULL;
    g_free (basename);
    g_free (path);
    return ok ? 0 : 6;
}
