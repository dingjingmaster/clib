#include "debug.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static int c_debug_key_equal (const char* key, const char* text, size_t length)
{
    size_t index;

    if (strlen (key) != length)
        return 0;
    for (index = 0; index < length; ++index) {
        char left = key[index];
        char right = text[index];

        if (left >= 'A' && left <= 'Z')
            left = (char)(left - 'A' + 'a');
        if (right >= 'A' && right <= 'Z')
            right = (char)(right - 'A' + 'a');
        if (left != right)
            return 0;
    }
    return 1;
}

uint32_t c_parse_debug_string (const char* string, const CDebugKey* keys, size_t count)
{
    uint32_t result = 0;
    bool     invert = false;
    size_t   index;

    if (string == NULL)
        return 0;
    if (keys == NULL && count != 0)
        return 0;
    if (c_debug_key_equal ("help", string, strlen (string))) {
        fputs ("Supported debug values:", stderr);
        for (index = 0; index < count; ++index)
            fprintf (stderr, " %s", keys[index].key);
        fputs (" all help\n", stderr);
        return 0;
    }
    while (*string != '\0') {
        const char* end = string + strcspn (string, ":;, \t");
        size_t      length = (size_t)(end - string);

        if (c_debug_key_equal ("all", string, length))
            invert = true;
        else {
            for (index = 0; index < count; ++index)
                if (c_debug_key_equal (keys[index].key, string, length))
                    result |= keys[index].value;
        }
        string = *end == '\0' ? end : end + 1;
    }
    if (invert) {
        uint32_t all = 0;

        for (index = 0; index < count; ++index)
            all |= keys[index].value;
        result = all & ~result;
    }
    return result;
}
