#include <clib/format.h>
#include <clib/memory.h>
#include <clib/string.h>

#include <errno.h>
#include <stdarg.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

static int format_twice (char** first, char** second, const char* format, ...)
{
    va_list args;

    va_start (args, format);
    *first = c_strdup_vprintf (format, args);
    *second = c_strdup_vprintf (format, args);
    va_end (args);
    return *first != NULL && *second != NULL ? 0 : -1;
}

int main (void)
{
    CString* string;
    char*    text;
    char*    first;
    char*    second;
    char     longText[2049];
    size_t   index;

    text = c_strdup_printf ("%s:%d:%0.2f", "value", 42, 1.5);
    CHECK (text != NULL);
    CHECK (strcmp (text, "value:42:1.50") == 0);
    c_free (text);
    {
        char buffer[5];

        CHECK (c_snprintf (buffer, sizeof (buffer), "%s", "abcdef") == 6);
        CHECK (strcmp (buffer, "abcd") == 0);
        CHECK (c_snprintf (NULL, 0, "%d", 1234) == 4);
        errno = 0;
        CHECK (c_snprintf (NULL, 1, "%s", "x") == -1 && errno == EINVAL);
    }

    text = c_strdup_printf ("%s", "");
    CHECK (text != NULL);
    CHECK (text[0] == '\0');
    c_free (text);

    text = c_format_size (0);
    CHECK (text != NULL && strcmp (text, "0 bytes") == 0);
    c_free (text);
    text = c_format_size (1);
    CHECK (text != NULL && strcmp (text, "1 byte") == 0);
    c_free (text);
    text = c_format_size (1000);
    CHECK (text != NULL && strcmp (text, "1.0\xC2\xA0kB") == 0);
    c_free (text);
    text = c_format_size_full (1024, C_FORMAT_SIZE_IEC_UNITS);
    CHECK (text != NULL && strcmp (text, "1.0\xC2\xA0KiB") == 0);
    c_free (text);
    text = c_format_size_full (1, C_FORMAT_SIZE_BITS);
    CHECK (text != NULL && strcmp (text, "8 bits") == 0);
    c_free (text);
    errno = 0;
    CHECK (c_format_size_full (1, 32) == NULL && errno == EINVAL);
    text = c_format_size_full (1000, C_FORMAT_SIZE_ONLY_VALUE);
    CHECK (text != NULL && strcmp (text, "1.0") == 0);
    c_free (text);
    text = c_format_size_full (1000, C_FORMAT_SIZE_ONLY_UNIT);
    CHECK (text != NULL && strcmp (text, "kB") == 0);
    c_free (text);
    text = c_format_size_full (1000, C_FORMAT_SIZE_LONG_FORMAT);
    CHECK (text != NULL && strcmp (text, "1.0\xC2\xA0kB (1000 bytes)") == 0);
    c_free (text);
    errno = 0;
    CHECK (c_format_size_full (1, C_FORMAT_SIZE_LONG_FORMAT | C_FORMAT_SIZE_ONLY_VALUE) == NULL && errno == EINVAL);
    text = c_format_size_for_display (1024);
    CHECK (text != NULL && strcmp (text, "1.0\xC2\xA0KB") == 0);
    c_free (text);

    CHECK (format_twice (&first, &second, "%s-%u", "same", 7u) == 0);
    CHECK (strcmp (first, "same-7") == 0);
    CHECK (strcmp (second, "same-7") == 0);
    c_free (first);
    c_free (second);

    for (index = 0; index < sizeof (longText) - 1; ++index) {
        longText[index] = (char)('a' + index % 26);
    }
    longText[sizeof (longText) - 1] = '\0';
    text = c_strdup_printf ("[%s]", longText);
    CHECK (text != NULL);
    CHECK (strlen (text) == strlen (longText) + 2);
    c_free (text);

    string = c_string_new ("prefix");
    CHECK (string != NULL);
    CHECK (c_string_append_printf (string, "-%d", 12) == 0);
    CHECK (strcmp (c_string_data (string), "prefix-12") == 0);
    CHECK (c_string_printf (string, "%08x", 0x2au) == 0);
    CHECK (strcmp (c_string_data (string), "0000002a") == 0);

    errno = 0;
    CHECK (c_string_printf (NULL, "%d", 1) == -1);
    CHECK (errno == EINVAL);
    CHECK (c_strdup_printf (NULL) == NULL);
    CHECK (errno == EINVAL);
    c_string_free (string);
    return 0;
}
