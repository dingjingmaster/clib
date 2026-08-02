#include <clib/memory.h>
#include <clib/variant-serialize.h>

#include <assert.h>
#include <stdint.h>
#include <string.h>

static uint32_t gsState = 0x6d2b79f5u;

static uint32_t next_random (void)
{
    gsState ^= gsState << 13;
    gsState ^= gsState >> 17;
    gsState ^= gsState << 5;
    return gsState;
}

static void exercise_text (const unsigned char* data, size_t size)
{
    CVariant* value;
    CVariant* reparsed;
    char*     canonical;
    size_t    canonicalSize;
    size_t    errorOffset;

    value = c_variant_from_text (c_string_view_from_data ((const char*)data, size), &errorOffset);
    if (value == NULL)
        return;
    assert (c_variant_to_text (value, &canonical, &canonicalSize) == 0);
    reparsed = c_variant_from_text (c_string_view_from_data (canonical, canonicalSize), &errorOffset);
    assert (reparsed != NULL);
    c_variant_unref (reparsed);
    c_free (canonical);
    c_variant_unref (value);
}

static void exercise_binary (const unsigned char* data, size_t size)
{
    CVariant*      value;
    CVariant*      reparsed;
    unsigned char* canonical;
    size_t         canonicalSize;
    size_t         errorOffset;

    value = c_variant_from_binary (c_string_view_from_data ((const char*)data, size), &errorOffset);
    if (value == NULL)
        return;
    assert (c_variant_to_binary (value, &canonical, &canonicalSize) == 0);
    reparsed = c_variant_from_binary (c_string_view_from_data ((const char*)canonical, canonicalSize), &errorOffset);
    assert (reparsed != NULL);
    c_variant_unref (reparsed);
    c_free (canonical);
    c_variant_unref (value);
}

static void check_text_vector (const char* input, const char* expected)
{
    CVariant* value;
    char*     canonical;
    size_t    canonicalSize;
    size_t    errorOffset;

    value = c_variant_from_text (c_string_view_from_cstr (input), &errorOffset);
    assert (value != NULL);
    assert (c_variant_to_text (value, &canonical, &canonicalSize) == 0);
    assert (canonicalSize == strlen (expected) && memcmp (canonical, expected, canonicalSize) == 0);
    c_free (canonical);
    c_variant_unref (value);
}

static void check_invalid_vectors (void)
{
    static const char* text[] = {"", "b2", "i", "i-", "u-1",
                                 "u18446744073709551616", "s1:", "x",
                                 "t1{b1", "a2{b1}"};
    static const unsigned char binary[][6] = {{'C', 'V', 'B', '1'},
                                              {'C', 'V', 'B', '1', 'B', '2'},
                                              {'C', 'V', 'B', '1', 'x'}};
    size_t index;
    size_t errorOffset;

    for (index = 0; index < sizeof (text) / sizeof (text[0]); ++index)
        assert (c_variant_from_text (c_string_view_from_cstr (text[index]), &errorOffset) == NULL);
    for (index = 0; index < sizeof (binary) / sizeof (binary[0]); ++index)
        assert (c_variant_from_binary (c_string_view_from_data ((const char*)binary[index],
                                                                index == 0 ? 4 : index == 1 ? 6 : 5),
                                       &errorOffset) == NULL);
}

static void mutate_and_exercise (const unsigned char* seed, size_t size)
{
    unsigned char mutated[192];
    size_t        index;
    size_t        mutationCount;

    assert (size <= sizeof (mutated));
    for (index = 0; index < 256; ++index) {
        size_t mutatedSize = size;

        memcpy (mutated, seed, size);
        mutationCount = 1 + next_random () % 4;
        while (mutationCount-- != 0) {
            size_t position = next_random () % (size + 1);
            if (position == mutatedSize && mutatedSize < sizeof (mutated)) {
                mutated[mutatedSize++] = (unsigned char)next_random ();
            } else if (mutatedSize != 0) {
                mutated[position % mutatedSize] = (unsigned char)next_random ();
            }
        }
        if (mutatedSize != 0 && (next_random () & 3u) == 0)
            mutatedSize = next_random () % (mutatedSize + 1);
        exercise_text (mutated, mutatedSize);
        exercise_binary (mutated, mutatedSize);
    }
}

int main (void)
{
    static const char* vectors[] = {"b0",
                                    "b1",
                                    "i-9223372036854775808",
                                    "i9223372036854775807",
                                    "u0",
                                    "u18446744073709551615",
                                    "s0:",
                                    "s4:a:b\n",
                                    "t0{}",
                                    "a0{}",
                                    "t4{b1i-9223372036854775808u18446744073709551615s4:a:b\n}",
                                    "a3{u0u1u18446744073709551615}"};
    size_t             index;

    check_text_vector (vectors[0], "b0");
    check_text_vector (vectors[1], "b1");
    check_text_vector (vectors[2], "i-9223372036854775808");
    check_text_vector (vectors[3], "i9223372036854775807");
    check_text_vector (vectors[4], "u0");
    check_text_vector (vectors[5], "u18446744073709551615");
    check_text_vector (vectors[6], "s0:");
    check_text_vector (vectors[7], "s4:a:b\n");
    check_text_vector (vectors[8], "t0{}");
    check_text_vector (vectors[9], "a0{}");
    check_text_vector (vectors[10], vectors[10]);
    check_text_vector (vectors[11], vectors[11]);
    check_invalid_vectors ();
    for (index = 0; index < sizeof (vectors) / sizeof (vectors[0]); ++index) {
        CVariant*      value;
        unsigned char* binary;
        size_t         binarySize;
        size_t         errorOffset;

        value = c_variant_from_text (c_string_view_from_cstr (vectors[index]), &errorOffset);
        assert (value != NULL && c_variant_to_binary (value, &binary, &binarySize) == 0);
        exercise_text ((const unsigned char*)vectors[index], strlen (vectors[index]));
        exercise_binary (binary, binarySize);
        mutate_and_exercise ((const unsigned char*)vectors[index], strlen (vectors[index]));
        mutate_and_exercise (binary, binarySize);
        c_free (binary);
        c_variant_unref (value);
    }
    return 0;
}
