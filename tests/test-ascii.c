#include <clib/ascii.h>

#include <errno.h>
#include <locale.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

int main (void)
{
    char     buffer[128];
    int64_t  signedValue;
    uint64_t unsignedValue;
    double   doubleValue;
    size_t   consumed;
    size_t   required;
    size_t   index;

    CHECK (c_ascii_isalnum ('A'));
    CHECK (c_ascii_isalnum ('9'));
    CHECK (!c_ascii_isalnum ('_'));
    CHECK (c_ascii_isalpha ('z'));
    CHECK (!c_ascii_isalpha ('7'));
    CHECK (c_ascii_iscntrl ('\n'));
    CHECK (!c_ascii_iscntrl (' '));
    CHECK (c_ascii_isdigit ('5'));
    CHECK (!c_ascii_isdigit ('x'));
    CHECK (c_ascii_isgraph ('!'));
    CHECK (!c_ascii_isgraph (' '));
    CHECK (c_ascii_islower ('m'));
    CHECK (!c_ascii_islower ('M'));
    CHECK (c_ascii_isprint (' '));
    CHECK (!c_ascii_isprint ('\x7f'));
    CHECK (c_ascii_ispunct ('!'));
    CHECK (!c_ascii_ispunct ('A'));
    CHECK (c_ascii_isspace ('\r'));
    CHECK (!c_ascii_isspace ('_'));
    CHECK (c_ascii_isupper ('Q'));
    CHECK (!c_ascii_isupper ('q'));
    CHECK (c_ascii_isxdigit ('f'));
    CHECK (c_ascii_isxdigit ('F'));
    CHECK (!c_ascii_isxdigit ('g'));
    CHECK (c_ascii_tolower ('Z') == 'z');
    CHECK (c_ascii_tolower (0xC0) == 0xC0);
    CHECK (c_ascii_toupper ('z') == 'Z');
    CHECK (c_ascii_toupper (0xE0) == 0xE0);
    CHECK (c_ascii_digit_value ('8') == 8);
    CHECK (c_ascii_digit_value ('x') == -1);
    CHECK (c_ascii_xdigit_value ('f') == 15);
    CHECK (c_ascii_xdigit_value ('F') == 15);
    CHECK (c_ascii_xdigit_value ('x') == -1);

    CHECK (c_ascii_to_int64 (c_string_view_from_cstr ("-9223372036854775808x"), 10, &signedValue, &consumed) == 0);
    CHECK (signedValue == INT64_MIN && consumed == 20);
    CHECK (c_ascii_to_int64 (c_string_view_from_cstr ("0x7f!"), 0, &signedValue, &consumed) == 0);
    CHECK (signedValue == 127 && consumed == 4);
    CHECK (c_ascii_to_uint64 (c_string_view_from_cstr ("18446744073709551615"), 10, &unsignedValue, &consumed) == 0);
    CHECK (unsignedValue == UINT64_MAX && consumed == 20);

    errno = 0;
    CHECK (c_ascii_to_int64 (c_string_view_from_cstr ("9223372036854775808"), 10, &signedValue, NULL) == -1);
    CHECK (errno == ERANGE);
    errno = 0;
    CHECK (c_ascii_to_uint64 (c_string_view_from_cstr ("-1"), 10, &unsignedValue, NULL) == -1);
    CHECK (errno == EINVAL);

    CHECK (c_ascii_from_int64 (INT64_MIN, 10, buffer, sizeof (buffer), &required) == 0);
    CHECK (strcmp (buffer, "-9223372036854775808") == 0 && required == 20);
    CHECK (c_ascii_from_uint64 (255, 16, buffer, sizeof (buffer), &required) == 0);
    CHECK (strcmp (buffer, "ff") == 0 && required == 2);
    errno = 0;
    CHECK (c_ascii_from_uint64 (255, 16, buffer, 2, &required) == -1);
    CHECK (errno == ERANGE && required == 2 && buffer[1] == '\0');

    CHECK (c_ascii_to_double (c_string_view_from_cstr ("-1.25e2tail"), &doubleValue, &consumed) == 0);
    CHECK (doubleValue == -125.0 && consumed == 7);
    CHECK (c_ascii_to_double (c_string_view_from_cstr ("inf"), &doubleValue, &consumed) == 0);
    CHECK (isinf (doubleValue));
    CHECK (c_ascii_to_double (c_string_view_from_cstr ("nan"), &doubleValue, &consumed) == 0);
    CHECK (isnan (doubleValue));

    doubleValue = 0.1;
    CHECK (c_ascii_from_double (doubleValue, buffer, sizeof (buffer), &required) == 0);
    CHECK (strchr (buffer, ',') == NULL);
    CHECK (c_ascii_to_double (c_string_view_from_cstr (buffer), &doubleValue, &consumed) == 0);
    CHECK (doubleValue == 0.1 && consumed == required);

    for (index = 1; index <= 1000; ++index) {
        double original = (double)index / 37.0;

        CHECK (c_ascii_from_double (original, buffer, sizeof (buffer), &required) == 0);
        CHECK (c_ascii_to_double (c_string_view_from_cstr (buffer), &doubleValue, &consumed) == 0);
        CHECK (doubleValue == original);
    }

    {
        const char* currentLocale = setlocale (LC_NUMERIC, NULL);
        char        savedLocale[128];
        const char* candidates[] = {"de_DE.UTF-8", "fr_FR.UTF-8", "de_DE.utf8", "fr_FR.utf8"};

        if (currentLocale != NULL && strlen (currentLocale) < sizeof (savedLocale)) {
            memcpy (savedLocale, currentLocale, strlen (currentLocale) + 1);
            for (index = 0; index < sizeof (candidates) / sizeof (candidates[0]); ++index) {
                if (setlocale (LC_NUMERIC, candidates[index]) != NULL) {
                    CHECK (c_ascii_to_double (c_string_view_from_cstr ("1.5"), &doubleValue, &consumed) == 0);
                    CHECK (doubleValue == 1.5);
                    CHECK (c_ascii_from_double (1.5, buffer, sizeof (buffer), &required) == 0);
                    CHECK (strcmp (buffer, "1.5") == 0);
                    break;
                }
            }
            CHECK (setlocale (LC_NUMERIC, savedLocale) != NULL);
        }
    }

    errno = 0;
    CHECK (c_ascii_to_double (c_string_view_from_cstr ("value"), &doubleValue, NULL) == -1);
    CHECK (errno == EINVAL);
    return 0;
}
