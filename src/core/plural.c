#include "plural.h"

#include <errno.h>
#include <stdbool.h>
#include <string.h>

static bool c_plural_language (CStringView locale, const char* language)
{
    size_t size = strlen (language);
    return locale.size >= size && memcmp (locale.data, language, size) == 0 &&
           (locale.size == size || locale.data[size] == '_' || locale.data[size] == '-');
}

int c_plural_index (CStringView locale, uint64_t n, size_t* index)
{
    uint64_t mod10;
    uint64_t mod100;
    if ((locale.data == NULL && locale.size != 0) || index == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_plural_language (locale, "ja") || c_plural_language (locale, "ko") || c_plural_language (locale, "th") ||
        c_plural_language (locale, "vi") || c_plural_language (locale, "zh")) {
        *index = 0;
    } else if (c_plural_language (locale, "fr") || c_plural_language (locale, "pt")) {
        *index = n <= 1 ? 0 : 1;
    } else if (c_plural_language (locale, "ru") || c_plural_language (locale, "uk") ||
               c_plural_language (locale, "be")) {
        mod10 = n % 10;
        mod100 = n % 100;
        *index = mod10 == 1 && mod100 != 11 ? 0 : (mod10 >= 2 && mod10 <= 4 && (mod100 < 12 || mod100 > 14) ? 1 : 2);
    } else if (c_plural_language (locale, "cs") || c_plural_language (locale, "sk")) {
        *index = n == 1 ? 0 : (n >= 2 && n <= 4 ? 1 : 2);
    } else if (c_plural_language (locale, "pl")) {
        mod10 = n % 10;
        mod100 = n % 100;
        *index = n == 1 ? 0 : (mod10 >= 2 && mod10 <= 4 && (mod100 < 12 || mod100 > 14) ? 1 : 2);
    } else {
        *index = n == 1 ? 0 : 1;
    }
    return 0;
}
