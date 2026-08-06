#include <clib/glib-compat.h>

int main (void)
{
    gchar* values[] = {(gchar*)"alpha", (gchar*)"beta", NULL};
    gchar buffer[8];
    gint32 signed32 = -1;
    guint32 unsigned32 = 1;
    gdouble number = 1.5;
    gchar* copy = g_strdup ("value");
    gchar* allocated = g_new0 (gchar, 4);
    gchar* joined;
    gchar* path;
    gchar* basename;
    gboolean ok;

    if (copy == NULL || allocated == NULL || signed32 != -1 || unsigned32 != 1 || number <= 1.0)
        return 1;
    allocated = g_renew (gchar, allocated, 8);
    if (allocated == NULL)
        return 1;
    g_clear_pointer (&allocated, g_free);
    ok = g_str_has_prefix (copy, "val") && g_str_is_ascii (copy);
    ok = ok && g_ascii_isdigit ('7') && g_ascii_tolower ('A') == 'a';
    ok = ok && g_strlcpy (buffer, "alpha", sizeof (buffer)) == 5;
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
