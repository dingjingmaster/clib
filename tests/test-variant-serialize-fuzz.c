#include <clib/memory.h>
#include <clib/variant-serialize.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

static uint32_t gState = 0x9e3779b9u;

static uint32_t next_random (void)
{
    gState ^= gState << 13;
    gState ^= gState >> 17;
    gState ^= gState << 5;
    return gState;
}

static CVariant* new_random_variant (size_t depth)
{
    CVariant* result;
    uint32_t  choice = next_random () % (depth < 3 ? 6u : 4u);
    if (choice == 0)
        return c_variant_new_boolean ((next_random () & 1u) != 0);
    if (choice == 1)
        return c_variant_new_int64 ((int64_t)((uint64_t)next_random () << 32 | next_random ()));
    if (choice == 2)
        return c_variant_new_uint64 ((uint64_t)next_random () << 32 | next_random ());
    if (choice == 3) {
        char text[12];
        size_t index;
        for (index = 0; index < sizeof (text); ++index)
            text[index] = (char)('a' + next_random () % 26);
        return c_variant_new_string (c_string_view_from_data (text, sizeof (text)));
    }
    if (choice == 4) {
        CVariant* children[4];
        size_t    count = next_random () % 5;
        size_t    index;
        for (index = 0; index < count; ++index) {
            children[index] = new_random_variant (depth + 1);
            if (children[index] == NULL) {
                while (index != 0)
                    c_variant_unref (children[--index]);
                return NULL;
            }
        }
        result = c_variant_new_tuple (children, count);
        for (index = 0; index < count; ++index)
            c_variant_unref (children[index]);
        return result;
    }
    {
        CVariant* children[4];
        size_t    count = next_random () % 5;
        size_t    index;
        for (index = 0; index < count; ++index) {
            children[index] = c_variant_new_uint64 (next_random ());
            if (children[index] == NULL) {
                while (index != 0)
                    c_variant_unref (children[--index]);
                return NULL;
            }
        }
        result = c_variant_new_array (children, count);
        for (index = 0; index < count; ++index)
            c_variant_unref (children[index]);
        return result;
    }
}

static void check_roundtrip (CVariant* value)
{
    char*          text;
    char*          canonical;
    unsigned char* binary;
    size_t         textSize;
    size_t         canonicalSize;
    size_t         binarySize;
    size_t         errorOffset;
    CVariant*      parsed;

    assert (c_variant_to_text (value, &text, &textSize) == 0);
    parsed = c_variant_from_text (c_string_view_from_data (text, textSize), &errorOffset);
    assert (parsed != NULL);
    assert (c_variant_to_text (parsed, &canonical, &canonicalSize) == 0);
    assert (textSize == canonicalSize && memcmp (text, canonical, textSize) == 0);
    c_free (canonical);
    c_variant_unref (parsed);
    assert (c_variant_to_binary (value, &binary, &binarySize) == 0);
    parsed = c_variant_from_binary (c_string_view_from_data ((const char*)binary, binarySize), &errorOffset);
    assert (parsed != NULL);
    c_variant_unref (parsed);
    c_free (binary);
    c_free (text);
}

static void check_invalid_text (void)
{
    static const char* inputs[] = {"", "b2", "u18446744073709551616", "x", "t1{b1", "a2{b1}"};
    size_t              index;
    size_t              errorOffset;
    for (index = 0; index < sizeof (inputs) / sizeof (inputs[0]); ++index)
        assert (c_variant_from_text (c_string_view_from_cstr (inputs[index]), &errorOffset) == NULL);
}

static void check_depth_limit (void)
{
    char*  input = c_malloc (65 * 4 + 3 + 65);
    size_t offset = 0;
    size_t index;
    size_t errorOffset;

    assert (input != NULL);
    for (index = 0; index < 65; ++index) {
        memcpy (input + offset, "t1{", 3);
        offset += 3;
    }
    memcpy (input + offset, "b1", 2);
    offset += 2;
    for (index = 0; index < 65; ++index)
        input[offset++] = '}';
    errno = 0;
    assert (c_variant_from_text (c_string_view_from_data (input, offset), &errorOffset) == NULL && errno == EOVERFLOW);
    c_free (input);
}

int main (void)
{
    CVariant* value;
    size_t    index;

    for (index = 0; index < 512; ++index) {
        value = new_random_variant (0);
        assert (value != NULL);
        check_roundtrip (value);
        c_variant_unref (value);
    }
    check_invalid_text ();
    check_depth_limit ();
    return 0;
}
