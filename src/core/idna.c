#include "idna.h"

#include <clib/memory.h>
#include <clib/unicode.h>

#include "utf8.h"

#include <errno.h>
#include <stdint.h>
#include <string.h>

typedef enum
{
    C_IDNA_PVALID,
    C_IDNA_CONTEXTJ,
    C_IDNA_CONTEXTO,
    C_IDNA_DISALLOWED,
    C_IDNA_UNASSIGNED
} CIdnaCategory;

typedef struct
{
    uint32_t      start;
    uint32_t      end;
    CIdnaCategory value;
} CIdnaRange;

typedef struct
{
    char*  data;
    size_t size;
    size_t capacity;
} CIdnaBuilder;

typedef struct
{
    uint32_t start;
    uint32_t end;
    unsigned kind;
    size_t   mappingOffset;
    size_t   mappingCount;
} CIdnaUts46Range;

static const CIdnaRange gsIdnaRanges[] = {
#include "generated/idna2008-ranges.h"
};

#include "generated/idna-uts46-mapping.h"

enum
{
    C_IDNA_UTS46_VALID,
    C_IDNA_UTS46_IGNORED,
    C_IDNA_UTS46_MAPPED,
    C_IDNA_UTS46_DEVIATION,
    C_IDNA_UTS46_DISALLOWED
};

static CIdnaCategory c_idna_category (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsIdnaRanges) / sizeof (gsIdnaRanges[0]);

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (codePoint < gsIdnaRanges[middle].start) {
            high = middle;
        } else if (codePoint > gsIdnaRanges[middle].end) {
            low = middle + 1;
        } else {
            return gsIdnaRanges[middle].value;
        }
    }
    return C_IDNA_UNASSIGNED;
}

static const CIdnaUts46Range* c_idna_uts46_range (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsIdnaUts46Ranges) / sizeof (gsIdnaUts46Ranges[0]);

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (codePoint < gsIdnaUts46Ranges[middle].start) {
            high = middle;
        } else if (codePoint > gsIdnaUts46Ranges[middle].end) {
            low = middle + 1;
        } else {
            return &gsIdnaUts46Ranges[middle];
        }
    }
    return NULL;
}

static int c_idna_error (size_t offset, size_t* errorOffset, int error)
{
    *errorOffset = offset;
    errno = error;
    return -1;
}

static bool c_idna_separator (uint32_t codePoint)
{
    return codePoint == 0x002e || codePoint == 0xff0e || codePoint == 0x3002 || codePoint == 0xff61;
}

static bool c_idna_is_virama (uint32_t codePoint)
{
    return c_unicode_combining_class (codePoint) == 9;
}

static bool c_idna_is_greek (uint32_t codePoint)
{
    CUnicodeScript script = c_unicode_script (codePoint);

    return script == C_UNICODE_SCRIPT_GREEK;
}

static bool c_idna_is_hebrew (uint32_t codePoint)
{
    CUnicodeScript script = c_unicode_script (codePoint);

    return script == C_UNICODE_SCRIPT_HEBREW;
}

static bool c_idna_is_japanese (uint32_t codePoint)
{
    CUnicodeScript script = c_unicode_script (codePoint);

    return script == C_UNICODE_SCRIPT_HAN || script == C_UNICODE_SCRIPT_HIRAGANA || script == C_UNICODE_SCRIPT_KATAKANA;
}

static int c_idna_builder_reserve (CIdnaBuilder* builder, size_t extra)
{
    size_t required;
    size_t capacity;
    char*  data;

    if (extra > SIZE_MAX - builder->size) {
        errno = EOVERFLOW;
        return -1;
    }
    required = builder->size + extra;
    if (required <= builder->capacity) {
        return 0;
    }
    capacity = builder->capacity == 0 ? 64 : builder->capacity;
    while (capacity < required) {
        if (capacity > SIZE_MAX / 2) {
            capacity = required;
            break;
        }
        capacity *= 2;
    }
    data = c_realloc (builder->data, capacity);
    if (data == NULL) {
        return -1;
    }
    builder->data = data;
    builder->capacity = capacity;
    return 0;
}

static int c_idna_builder_append (CIdnaBuilder* builder, const char* data, size_t size)
{
    if (c_idna_builder_reserve (builder, size) != 0) {
        return -1;
    }
    if (size != 0) {
        memcpy (builder->data + builder->size, data, size);
    }
    builder->size += size;
    return 0;
}

static unsigned c_idna_adapt (uint64_t delta, uint64_t points, bool first)
{
    uint64_t k = 0;

    delta = first ? delta / 700 : delta / 2;
    delta += delta / points;
    while (delta > 455) {
        delta /= 35;
        k += 36;
    }
    return (unsigned)(k + (36 * delta) / (delta + 38));
}

static char c_idna_digit (unsigned value)
{
    return (char)(value < 26 ? 'a' + value : '0' + value - 26);
}

static int c_idna_decode_digit (unsigned char value)
{
    if (value >= 'a' && value <= 'z') {
        return value - 'a';
    }
    if (value >= 'A' && value <= 'Z') {
        return value - 'A';
    }
    if (value >= '0' && value <= '9') {
        return value - '0' + 26;
    }
    return -1;
}

static int c_idna_punycode (const uint32_t* codePoints, size_t count, char** result, size_t* resultSize)
{
    char*    output;
    size_t   capacity;
    size_t   outputSize = 0;
    size_t   basic = 0;
    size_t   handled;
    size_t   index;
    uint32_t n = 128;
    uint64_t delta = 0;
    unsigned bias = 72;

    if (count > (SIZE_MAX - 16) / 6) {
        errno = EOVERFLOW;
        return -1;
    }
    capacity = count * 6 + 16;
    output = c_malloc (capacity);
    if (output == NULL) {
        return -1;
    }
    for (index = 0; index < count; index++) {
        if (codePoints[index] < 0x80) {
            output[outputSize++] = (char)codePoints[index];
            basic++;
        }
    }
    handled = basic;
    if (basic != 0 && basic != count) {
        output[outputSize++] = '-';
    }
    while (handled < count) {
        uint32_t minimum = UINT32_MAX;

        for (index = 0; index < count; index++) {
            if (codePoints[index] >= n && codePoints[index] < minimum) {
                minimum = codePoints[index];
            }
        }
        if (minimum == UINT32_MAX || minimum < n || (minimum - n) > UINT64_MAX / (handled + 1)) {
            c_free (output);
            errno = EOVERFLOW;
            return -1;
        }
        delta += (uint64_t)(minimum - n) * (handled + 1);
        n = minimum;
        for (index = 0; index < count; index++) {
            if (codePoints[index] < n) {
                if (delta == UINT64_MAX) {
                    c_free (output);
                    errno = EOVERFLOW;
                    return -1;
                }
                delta++;
            }
            if (codePoints[index] == n) {
                uint64_t q = delta;
                unsigned k = 36;

                while (q >= (k <= bias ? 1 : k >= bias + 26 ? 26 : k - bias)) {
                    unsigned threshold = k <= bias ? 1 : k >= bias + 26 ? 26 : k - bias;

                    if (outputSize >= capacity) {
                        c_free (output);
                        errno = EOVERFLOW;
                        return -1;
                    }
                    output[outputSize++] = c_idna_digit (threshold + (unsigned)((q - threshold) % (36 - threshold)));
                    q = (q - threshold) / (36 - threshold);
                    k += 36;
                }
                if (outputSize >= capacity) {
                    c_free (output);
                    errno = EOVERFLOW;
                    return -1;
                }
                output[outputSize++] = c_idna_digit ((unsigned)q);
                bias = c_idna_adapt (delta, handled + 1, handled == basic);
                delta = 0;
                handled++;
            }
        }
        if (n == UINT32_MAX) {
            c_free (output);
            errno = EOVERFLOW;
            return -1;
        }
        n++;
        delta++;
    }
    *result = output;
    *resultSize = outputSize;
    return 0;
}

static int c_idna_punycode_decode (const char* input, size_t inputSize, uint32_t** result, size_t* resultCount)
{
    uint32_t* codePoints;
    size_t    capacity;
    size_t    count = 0;
    size_t    delimiter = SIZE_MAX;
    size_t    index;
    uint32_t  n = 128;
    uint64_t  i = 0;
    unsigned  bias = 72;

    if (inputSize > SIZE_MAX - 1) {
        errno = EOVERFLOW;
        return -1;
    }
    capacity = inputSize + 1;
    codePoints = c_malloc_array (capacity, sizeof (*codePoints));
    if (codePoints == NULL) {
        return -1;
    }
    for (index = 0; index < inputSize; index++) {
        if (input[index] == '-') {
            delimiter = index;
        }
    }
    if (delimiter != SIZE_MAX) {
        for (index = 0; index < delimiter; index++) {
            unsigned char value = (unsigned char)input[index];

            if (value >= 0x80) {
                c_free (codePoints);
                errno = EILSEQ;
                return -1;
            }
            codePoints[count++] = value;
        }
        index = delimiter + 1;
    } else {
        index = 0;
    }
    while (index < inputSize) {
        uint64_t oldI = i;
        uint64_t weight = 1;
        unsigned k = 36;
        int      digit;

        do {
            uint64_t threshold;

            if (index >= inputSize || (digit = c_idna_decode_digit ((unsigned char)input[index++])) < 0) {
                c_free (codePoints);
                errno = EILSEQ;
                return -1;
            }
            if ((uint64_t)digit > (UINT64_MAX - i) / weight) {
                c_free (codePoints);
                errno = EOVERFLOW;
                return -1;
            }
            i += (uint64_t)digit * weight;
            threshold = k <= bias ? 1 : k >= bias + 26 ? 26 : k - bias;
            if ((unsigned)digit < threshold) {
                break;
            }
            if (weight > UINT64_MAX / (36 - threshold)) {
                c_free (codePoints);
                errno = EOVERFLOW;
                return -1;
            }
            weight *= 36 - threshold;
            k += 36;
        } while (true);
        bias = c_idna_adapt (i - oldI, count + 1, count == 0);
        if (i / (count + 1) > UINT32_MAX - n) {
            c_free (codePoints);
            errno = EOVERFLOW;
            return -1;
        }
        n += (uint32_t)(i / (count + 1));
        i %= count + 1;
        if (n > 0x10ffff || (n >= 0xd800 && n <= 0xdfff)) {
            c_free (codePoints);
            errno = EILSEQ;
            return -1;
        }
        if (count >= capacity - 1) {
            c_free (codePoints);
            errno = EOVERFLOW;
            return -1;
        }
        memmove (&codePoints[i + 1], &codePoints[i], (count - (size_t)i) * sizeof (*codePoints));
        codePoints[i] = n;
        count++;
        i++;
    }
    *result = codePoints;
    *resultCount = count;
    return 0;
}

static bool c_idna_context_valid (const uint32_t* codePoints, size_t count, size_t index)
{
    uint32_t codePoint = codePoints[index];
    size_t   previous = index;
    size_t   next = index + 1;

    while (previous != 0) {
        --previous;
        if (c_unicode_combining_class (codePoints[previous]) == 0) {
            break;
        }
    }
    while (next < count && c_unicode_combining_class (codePoints[next]) != 0) {
        ++next;
    }
    if (codePoint == 0x200c || codePoint == 0x200d) {
        return index != 0 && c_idna_is_virama (codePoints[index - 1]);
    }
    if (codePoint == 0x00b7) {
        return index != 0 && next < count && codePoints[index - 1] == 'l' && codePoints[next] == 'l';
    }
    if (codePoint == 0x0375) {
        return next < count && c_idna_is_greek (codePoints[next]);
    }
    if (codePoint == 0x05f3 || codePoint == 0x05f4) {
        return index != 0 && c_idna_is_hebrew (codePoints[index - 1]);
    }
    if (codePoint == 0x30fb) {
        for (size_t i = 0; i < count; i++) {
            if (c_idna_is_japanese (codePoints[i])) {
                return true;
            }
        }
        return false;
    }
    if (codePoint >= 0x0660 && codePoint <= 0x0669) {
        for (size_t i = 0; i < count; i++) {
            if (codePoints[i] >= 0x06f0 && codePoints[i] <= 0x06f9) {
                return false;
            }
        }
        return true;
    }
    if (codePoint >= 0x06f0 && codePoint <= 0x06f9) {
        for (size_t i = 0; i < count; i++) {
            if (codePoints[i] >= 0x0660 && codePoints[i] <= 0x0669) {
                return false;
            }
        }
        return true;
    }
    return false;
}

static int c_idna_validate_label (const uint32_t* codePoints, size_t count, size_t offset, size_t* errorOffset,
                                  bool strict)
{
    CUnicodeBidiClass firstBidi;
    CUnicodeBidiClass lastBidi;
    bool              rtl = false;
    bool              arabicNumber = false;
    bool              europeanNumber = false;
    bool              japanese = false;
    size_t            index;

    if (count == 0) {
        return c_idna_error (offset, errorOffset, EILSEQ);
    }
    if (strict && (c_unicode_category (codePoints[0]) == C_UNICODE_CATEGORY_Mn ||
                   c_unicode_category (codePoints[0]) == C_UNICODE_CATEGORY_Mc ||
                   c_unicode_category (codePoints[0]) == C_UNICODE_CATEGORY_Me)) {
        return c_idna_error (offset, errorOffset, EILSEQ);
    }
    if (strict && (codePoints[0] == '-' || codePoints[count - 1] == '-' ||
                   (count >= 4 && codePoints[2] == '-' && codePoints[3] == '-'))) {
        return c_idna_error (offset, errorOffset, EILSEQ);
    }
    for (index = 0; index < count; index++) {
        CIdnaCategory     category = c_idna_category (codePoints[index]);
        CUnicodeBidiClass bidi = c_unicode_bidi_class (codePoints[index]);

        if ((strict && (category == C_IDNA_DISALLOWED || category == C_IDNA_UNASSIGNED)) ||
            (strict && (category == C_IDNA_CONTEXTJ || category == C_IDNA_CONTEXTO) &&
             !c_idna_context_valid (codePoints, count, index))) {
            return c_idna_error (offset, errorOffset, EILSEQ);
        }
        if (c_idna_is_japanese (codePoints[index])) {
            japanese = true;
        }
        if (bidi == C_UNICODE_BIDI_R || bidi == C_UNICODE_BIDI_AL || bidi == C_UNICODE_BIDI_AN) {
            rtl = true;
        }
        arabicNumber = arabicNumber || bidi == C_UNICODE_BIDI_AN;
        europeanNumber = europeanNumber || bidi == C_UNICODE_BIDI_EN;
    }
    (void)japanese;
    if (!strict) {
        return 0;
    }
    firstBidi = c_unicode_bidi_class (codePoints[0]);
    lastBidi = c_unicode_bidi_class (codePoints[count - 1]);
    if (rtl) {
        if (firstBidi != C_UNICODE_BIDI_R && firstBidi != C_UNICODE_BIDI_AL) {
            return c_idna_error (offset, errorOffset, EILSEQ);
        }
        if (lastBidi != C_UNICODE_BIDI_R && lastBidi != C_UNICODE_BIDI_AL && lastBidi != C_UNICODE_BIDI_EN &&
            lastBidi != C_UNICODE_BIDI_AN) {
            return c_idna_error (offset, errorOffset, EILSEQ);
        }
        if (arabicNumber && europeanNumber) {
            return c_idna_error (offset, errorOffset, EILSEQ);
        }
    } else if (firstBidi != C_UNICODE_BIDI_L || (lastBidi != C_UNICODE_BIDI_L && lastBidi != C_UNICODE_BIDI_EN)) {
        return c_idna_error (offset, errorOffset, EILSEQ);
    }
    return 0;
}

static int c_idna_append_label (CIdnaBuilder* builder, CStringView label, size_t offset, size_t* errorOffset,
                                bool strict)
{
    char*     normalized = NULL;
    char*     punycode = NULL;
    uint32_t* codePoints = NULL;
    uint32_t* aceCodePoints = NULL;
    size_t    normalizedSize;
    size_t    count = 0;
    size_t    inputOffset = 0;
    size_t    index;
    size_t    required;
    size_t    width;
    size_t    aceCount = 0;
    int       result = -1;

    if (c_unicode_normalize (label, C_UNICODE_NORMALIZATION_NFC, NULL, 0, &normalizedSize) != -1 && errno != ERANGE) {
        return c_idna_error (offset, errorOffset, EILSEQ);
    }
    normalized = c_malloc (normalizedSize == 0 ? 1 : normalizedSize);
    if (normalized == NULL) {
        return -1;
    }
    if (c_unicode_normalize (label, C_UNICODE_NORMALIZATION_NFC, normalized, normalizedSize, &normalizedSize) != 0) {
        goto cleanup;
    }
    while (inputOffset < normalizedSize) {
        uint32_t codePoint;

        if (c_utf8_decode ((CStringView){normalized + inputOffset, normalizedSize - inputOffset}, &codePoint, &width) !=
            0) {
            c_idna_error (offset + inputOffset, errorOffset, EILSEQ);
            goto cleanup;
        }
        count++;
        inputOffset += width;
    }
    codePoints = c_malloc_array (count == 0 ? 1 : count, sizeof (*codePoints));
    if (codePoints == NULL) {
        goto cleanup;
    }
    inputOffset = 0;
    index = 0;
    while (inputOffset < normalizedSize) {
        (void)c_utf8_decode ((CStringView){normalized + inputOffset, normalizedSize - inputOffset}, &codePoints[index],
                             &width);
        inputOffset += width;
        index++;
    }
    if (c_idna_validate_label (codePoints, count, offset, errorOffset, strict) != 0) {
        goto cleanup;
    }
    if (count > 63) {
        c_idna_error (offset + 63, errorOffset, ERANGE);
        goto cleanup;
    }
    if (count != 0 && count == normalizedSize) {
        for (index = 0; index < count; index++) {
            char value = (char)codePoints[index];

            if (value >= 'A' && value <= 'Z') {
                c_idna_error (offset + index, errorOffset, EILSEQ);
                goto cleanup;
            }
        }
        if (!strict && normalizedSize >= 4 && normalized[0] == 'x' && normalized[1] == 'n' && normalized[2] == '-' &&
            normalized[3] == '-') {
            bool basic = true;

            if (normalizedSize == 4) {
                c_idna_error (offset, errorOffset, EILSEQ);
                goto cleanup;
            }
            (void)c_idna_punycode_decode (normalized + 4, normalizedSize - 4, &aceCodePoints, &aceCount);
            if (aceCodePoints != NULL && aceCount != 0) {
                for (index = 0; index < aceCount; index++) {
                    if (aceCodePoints[index] >= 0x80) {
                        basic = false;
                        break;
                    }
                }
            }
            if (aceCodePoints != NULL && aceCount != 0 && basic) {
                for (index = 0; index < aceCount; index++) {
                    char value = (char)aceCodePoints[index];

                    if (c_idna_builder_append (builder, &value, 1) != 0) {
                        goto cleanup;
                    }
                }
            } else if (c_idna_builder_append (builder, normalized, normalizedSize) != 0) {
                goto cleanup;
            }
        } else if (c_idna_builder_append (builder, normalized, normalizedSize) != 0) {
            goto cleanup;
        }
    } else {
        if (c_idna_punycode (codePoints, count, &punycode, &required) != 0) {
            goto cleanup;
        }
        if (required > SIZE_MAX - 4 || required + 4 > 63) {
            c_idna_error (offset, errorOffset, ERANGE);
            goto cleanup;
        }
        if (c_idna_builder_append (builder, "xn--", 4) != 0 ||
            c_idna_builder_append (builder, punycode, required) != 0) {
            goto cleanup;
        }
    }
    result = 0;
cleanup:
    c_free (punycode);
    c_free (codePoints);
    c_free (aceCodePoints);
    c_free (normalized);
    return result;
}

static int c_idna_to_ascii_internal (CStringView domain, char* buffer, size_t capacity, size_t* required,
                                     size_t* errorOffset, bool strict)
{
    CIdnaBuilder builder = {NULL, 0, 0};
    size_t       labelStart = 0;
    size_t       offset = 0;
    size_t       width;
    uint32_t     codePoint;
    bool         trailingRoot = false;

    if ((domain.data == NULL && domain.size != 0) || (buffer == NULL && capacity != 0) || required == NULL ||
        errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    *required = 0;
    *errorOffset = domain.size;
    if (c_utf8_validate_with_error (domain, errorOffset) != 0) {
        return -1;
    }
    while (offset < domain.size) {
        (void)c_utf8_decode ((CStringView){domain.data + offset, domain.size - offset}, &codePoint, &width);
        if (c_idna_separator (codePoint)) {
            if (offset == labelStart ||
                c_idna_append_label (&builder, (CStringView){domain.data + labelStart, offset - labelStart}, labelStart,
                                     errorOffset, strict) != 0) {
                c_free (builder.data);
                return -1;
            }
            if (c_idna_builder_append (&builder, ".", 1) != 0) {
                c_free (builder.data);
                return -1;
            }
            labelStart = offset + width;
            trailingRoot = labelStart == domain.size;
        }
        offset += width;
    }
    if (labelStart != domain.size) {
        if (c_idna_append_label (&builder, (CStringView){domain.data + labelStart, domain.size - labelStart},
                                 labelStart, errorOffset, strict) != 0) {
            c_free (builder.data);
            return -1;
        }
    } else if (!trailingRoot) {
        c_free (builder.data);
        return c_idna_error (domain.size, errorOffset, EILSEQ);
    }
    if (builder.size == 0 || builder.size > (strict ? 255 : 253) || (!strict && trailingRoot)) {
        c_free (builder.data);
        return c_idna_error (builder.size > (strict ? 255 : 253) ? (strict ? 255 : 253) : 0, errorOffset, ERANGE);
    }
    *required = builder.size;
    if (capacity < builder.size) {
        c_free (builder.data);
        errno = ERANGE;
        return -1;
    }
    if (builder.size != 0) {
        memcpy (buffer, builder.data, builder.size);
    }
    c_free (builder.data);
    return 0;
}

int c_idna_to_ascii (CStringView domain, char* buffer, size_t capacity, size_t* required, size_t* errorOffset)
{
    return c_idna_to_ascii_internal (domain, buffer, capacity, required, errorOffset, true);
}

static bool c_idna_ace_prefix (const char* label, size_t size)
{
    return size >= 4 && (label[0] == 'x' || label[0] == 'X') && (label[1] == 'n' || label[1] == 'N') &&
           label[2] == '-' && label[3] == '-';
}

static int c_idna_append_unicode_label (CIdnaBuilder* builder, const char* label, size_t size, size_t offset,
                                        size_t* errorOffset)
{
    uint32_t* codePoints = NULL;
    char*     encoded = NULL;
    char*     roundtrip = NULL;
    size_t    count = 0;
    size_t    index;
    size_t    width;
    size_t    encodedSize = 0;
    size_t    roundtripSize;
    int       result = -1;

    if (size > 63) {
        return c_idna_error (offset + 63, errorOffset, ERANGE);
    }
    if (c_idna_ace_prefix (label, size)) {
        if (size == 4 || c_idna_punycode_decode (label + 4, size - 4, &codePoints, &count) != 0 || count == 0) {
            c_idna_error (offset, errorOffset, errno == ENOMEM || errno == EOVERFLOW ? errno : EILSEQ);
            goto cleanup;
        }
        if (c_idna_validate_label (codePoints, count, offset, errorOffset, true) != 0) {
            goto cleanup;
        }
        encoded = c_malloc (count * 4 + 1);
        if (encoded == NULL) {
            goto cleanup;
        }
        for (index = 0; index < count; index++) {
            if (c_utf8_encode (codePoints[index], encoded + encodedSize, count * 4 + 1 - encodedSize, &width) != 0) {
                c_idna_error (offset, errorOffset, EILSEQ);
                goto cleanup;
            }
            encodedSize += width;
        }
        if (c_idna_punycode (codePoints, count, &roundtrip, &roundtripSize) != 0 || roundtripSize + 4 != size) {
            c_idna_error (offset, errorOffset, errno == ENOMEM || errno == EOVERFLOW ? errno : EILSEQ);
            goto cleanup;
        }
        for (index = 0; index < roundtripSize; index++) {
            char expected = label[index + 4];
            char actual = roundtrip[index];

            if (expected >= 'A' && expected <= 'Z') {
                expected = (char)(expected - 'A' + 'a');
            }
            if (expected != actual) {
                c_idna_error (offset, errorOffset, EILSEQ);
                goto cleanup;
            }
        }
        if (c_idna_builder_append (builder, encoded, encodedSize) != 0) {
            goto cleanup;
        }
    } else {
        codePoints = c_malloc_array (size == 0 ? 1 : size, sizeof (*codePoints));
        if (codePoints == NULL) {
            goto cleanup;
        }
        for (index = 0; index < size; index++) {
            codePoints[index] = (unsigned char)label[index];
        }
        count = size;
        if (c_idna_validate_label (codePoints, count, offset, errorOffset, true) != 0 ||
            c_idna_builder_append (builder, label, size) != 0) {
            goto cleanup;
        }
    }
    result = 0;
cleanup:
    c_free (roundtrip);
    c_free (encoded);
    c_free (codePoints);
    return result;
}

int c_idna_to_unicode (CStringView domain, char* buffer, size_t capacity, size_t* required, size_t* errorOffset)
{
    CIdnaBuilder builder = {NULL, 0, 0};
    size_t       labelStart = 0;
    size_t       index;
    bool         trailingRoot = false;

    if ((domain.data == NULL && domain.size != 0) || (buffer == NULL && capacity != 0) || required == NULL ||
        errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    *required = 0;
    *errorOffset = domain.size;
    for (index = 0; index < domain.size; index++) {
        unsigned char value = (unsigned char)domain.data[index];

        if (value >= 0x80) {
            return c_idna_error (index, errorOffset, EILSEQ);
        }
        if (value == '.') {
            if (index == labelStart || c_idna_append_unicode_label (&builder, domain.data + labelStart,
                                                                    index - labelStart, labelStart, errorOffset) != 0) {
                c_free (builder.data);
                return -1;
            }
            if (c_idna_builder_append (&builder, ".", 1) != 0) {
                c_free (builder.data);
                return -1;
            }
            labelStart = index + 1;
            trailingRoot = labelStart == domain.size;
        }
    }
    if (labelStart != domain.size) {
        if (c_idna_append_unicode_label (&builder, domain.data + labelStart, domain.size - labelStart, labelStart,
                                         errorOffset) != 0) {
            c_free (builder.data);
            return -1;
        }
    } else if (!trailingRoot) {
        c_free (builder.data);
        return c_idna_error (domain.size, errorOffset, EILSEQ);
    }
    if (builder.size == 0 || builder.size > 255) {
        c_free (builder.data);
        return c_idna_error (builder.size > 255 ? 255 : 0, errorOffset, ERANGE);
    }
    *required = builder.size;
    if (capacity < builder.size) {
        c_free (builder.data);
        errno = ERANGE;
        return -1;
    }
    memcpy (buffer, builder.data, builder.size);
    c_free (builder.data);
    return 0;
}

int c_idna_uts46_to_ascii (CStringView domain, char* buffer, size_t capacity, size_t* required, size_t* errorOffset)
{
    CIdnaBuilder mapped = {NULL, 0, 0};
    size_t       offset = 0;
    size_t       width;
    uint32_t     codePoint;
    int          result;

    if ((domain.data == NULL && domain.size != 0) || (buffer == NULL && capacity != 0) || required == NULL ||
        errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    *required = 0;
    *errorOffset = domain.size;
    if (c_utf8_validate_with_error (domain, errorOffset) != 0) {
        return -1;
    }
    while (offset < domain.size) {
        const CIdnaUts46Range* range;
        size_t                 index;
        size_t                 count;
        size_t                 inputWidth;

        (void)c_utf8_decode ((CStringView){domain.data + offset, domain.size - offset}, &codePoint, &inputWidth);
        range = c_idna_uts46_range (codePoint);
        if (range == NULL) {
            c_free (mapped.data);
            return c_idna_error (offset, errorOffset, EILSEQ);
        }
        if (range->kind == C_IDNA_UTS46_IGNORED) {
            offset += inputWidth;
            continue;
        }
        if (range->kind == C_IDNA_UTS46_MAPPED) {
            count = range->mappingCount;
            for (index = 0; index < count; index++) {
                char encoded[4];

                if (c_utf8_encode (gsIdnaUts46Map[range->mappingOffset + index], encoded, sizeof (encoded), &width) !=
                        0 ||
                    c_idna_builder_append (&mapped, encoded, width) != 0) {
                    c_free (mapped.data);
                    return -1;
                }
            }
        } else {
            char encoded[4];

            if (c_utf8_encode (codePoint, encoded, sizeof (encoded), &width) != 0 ||
                c_idna_builder_append (&mapped, encoded, width) != 0) {
                c_free (mapped.data);
                return -1;
            }
        }
        offset += inputWidth;
    }
    result = c_idna_to_ascii_internal ((CStringView){mapped.data, mapped.size}, buffer, capacity, required, errorOffset,
                                       false);
    c_free (mapped.data);
    return result;
}

int c_idna_uts46_to_unicode (CStringView domain, char* buffer, size_t capacity, size_t* required, size_t* errorOffset)
{
    char*  ascii = NULL;
    size_t asciiSize = 0;
    size_t asciiErrorOffset;
    int    result;

    if (required == NULL || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_idna_uts46_to_ascii (domain, NULL, 0, &asciiSize, &asciiErrorOffset) != 0 && errno != ERANGE) {
        *required = 0;
        *errorOffset = asciiErrorOffset;
        return -1;
    }
    ascii = c_malloc (asciiSize == 0 ? 1 : asciiSize);
    if (ascii == NULL) {
        return -1;
    }
    if (c_idna_uts46_to_ascii (domain, ascii, asciiSize, &asciiSize, &asciiErrorOffset) != 0) {
        c_free (ascii);
        *required = 0;
        *errorOffset = asciiErrorOffset;
        return -1;
    }
    result = c_idna_to_unicode ((CStringView){ascii, asciiSize}, buffer, capacity, required, errorOffset);
    c_free (ascii);
    return result;
}
