#include "unicode.h"

#include "memory.h"
#include "utf8.h"

#include <errno.h>
#include <stddef.h>
#include <string.h>

typedef struct
{
    uint32_t start;
    uint32_t end;
} CUnicodeRange;

typedef struct
{
    uint32_t start;
    uint32_t end;
    uint8_t  value;
} CUnicodeCombiningClassRange;

static const CUnicodeRange gsUnicodePatternSyntaxRanges[] = {
#include "generated/unicode-pattern-syntax-ranges.h"
};

static const CUnicodeRange gsUnicodeTerminalPunctuationRanges[] = {
#include "generated/unicode-terminal-punctuation-ranges.h"
};

static const CUnicodeRange gsUnicodeOtherMathRanges[] = {
#include "generated/unicode-other-math-ranges.h"
};

static const CUnicodeRange gsUnicodeOtherAlphabeticRanges[] = {
#include "generated/unicode-other-alphabetic-ranges.h"
};

static const CUnicodeRange gsUnicodeDiacriticRanges[] = {
#include "generated/unicode-diacritic-ranges.h"
};

static const CUnicodeRange gsUnicodeExtendedPictographicRanges[] = {
#include "generated/unicode-extended-pictographic-ranges.h"
};

static const CUnicodeCombiningClassRange gsUnicodeCombiningClassRanges[] = {
#include "generated/unicode-combining-class-ranges.h"
};

static bool c_unicode_range_contains (uint32_t codePoint, const CUnicodeRange* ranges, size_t rangeCount)
{
    size_t low = 0;
    size_t high = rangeCount;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (codePoint < ranges[middle].start) {
            high = middle;
        } else if (codePoint > ranges[middle].end) {
            low = middle + 1;
        } else {
            return true;
        }
    }
    return false;
}

typedef struct
{
    uint32_t         start;
    uint32_t         end;
    CUnicodeCategory category;
} CUnicodeCategoryRange;

typedef struct
{
    uint32_t source;
    uint32_t target;
} CUnicodeMapping;

typedef struct
{
    uint32_t source;
    uint8_t  compatibility;
    uint8_t  length;
    uint32_t values[18];
} CUnicodeDecomposition;

typedef struct
{
    uint32_t first;
    uint32_t second;
    uint32_t composed;
} CUnicodeComposition;

typedef struct
{
    uint32_t               start;
    uint32_t               end;
    CUnicodeLineBreakClass value;
} CUnicodeLineBreakRange;

typedef struct
{
    uint32_t               start;
    uint32_t               end;
    CUnicodeEastAsianWidth value;
} CUnicodeEastAsianWidthRange;

typedef struct
{
    uint32_t          start;
    uint32_t          end;
    CUnicodeBidiClass value;
} CUnicodeBidiRange;

typedef struct
{
    uint32_t                   start;
    uint32_t                   end;
    CUnicodeGraphemeBreakClass value;
} CUnicodeGraphemeBreakRange;

typedef struct
{
    uint32_t                        start;
    uint32_t                        end;
    CUnicodeIndicConjunctBreakClass value;
} CUnicodeIndicConjunctBreakRange;

typedef struct
{
    uint32_t               start;
    uint32_t               end;
    CUnicodeWordBreakClass value;
} CUnicodeWordBreakRange;

typedef struct
{
    uint32_t                   start;
    uint32_t                   end;
    CUnicodeSentenceBreakClass value;
} CUnicodeSentenceBreakRange;

typedef struct
{
    uint32_t       start;
    uint32_t       end;
    CUnicodeScript value;
} CUnicodeScriptRange;

static const CUnicodeCategoryRange gsUnicodeCategoryRanges[] = {
#include "generated/unicode-category-ranges.h"
};

static const size_t gsUnicodeCategoryRangeCount =
    sizeof (gsUnicodeCategoryRanges) / sizeof (gsUnicodeCategoryRanges[0]);

static const CUnicodeMapping gsUnicodeUppercaseMappings[] = {
#include "generated/unicode-uppercase-mappings.h"
};

static const CUnicodeMapping gsUnicodeLowercaseMappings[] = {
#include "generated/unicode-lowercase-mappings.h"
};

static const CUnicodeMapping gsUnicodeTitlecaseMappings[] = {
#include "generated/unicode-titlecase-mappings.h"
};

static const CUnicodeDecomposition gsUnicodeDecompositions[] = {
#include "generated/unicode-decomposition-mappings.h"
};

static const CUnicodeComposition gsUnicodeCompositions[] = {
#include "generated/unicode-composition-mappings.h"
};

static const CUnicodeLineBreakRange gsUnicodeLineBreakRanges[] = {
#include "generated/unicode-line-break-ranges.h"
};

static const CUnicodeEastAsianWidthRange gsUnicodeEastAsianWidthRanges[] = {
#include "generated/unicode-east-asian-width-ranges.h"
};

static const CUnicodeBidiRange gsUnicodeBidiRanges[] = {
#include "generated/unicode-bidi-ranges.h"
};

static const CUnicodeGraphemeBreakRange gsUnicodeGraphemeBreakRanges[] = {
#include "generated/unicode-grapheme-break-ranges.h"
};

static const CUnicodeIndicConjunctBreakRange gsUnicodeIndicConjunctBreakRanges[] = {
#include "generated/unicode-indic-conjunct-break-ranges.h"
};

static const CUnicodeWordBreakRange gsUnicodeWordBreakRanges[] = {
#include "generated/unicode-word-break-ranges.h"
};

static const CUnicodeSentenceBreakRange gsUnicodeSentenceBreakRanges[] = {
#include "generated/unicode-sentence-break-ranges.h"
};

static const CUnicodeScriptRange gsUnicodeScriptRanges[] = {
#include "generated/unicode-script-ranges.h"
};

static const CUnicodeDecomposition* c_unicode_find_decomposition (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeDecompositions) / sizeof (gsUnicodeDecompositions[0]);

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (codePoint < gsUnicodeDecompositions[middle].source) {
            high = middle;
        } else if (codePoint > gsUnicodeDecompositions[middle].source) {
            low = middle + 1;
        } else {
            return &gsUnicodeDecompositions[middle];
        }
    }
    return NULL;
}

bool c_unicode_compose (uint32_t starter, uint32_t combining, uint32_t* composed)
{
    const uint32_t sBase = 0xac00;
    const uint32_t lBase = 0x1100;
    const uint32_t vBase = 0x1161;
    const uint32_t tBase = 0x11a7;
    const uint32_t lCount = 19;
    const uint32_t vCount = 21;
    const uint32_t tCount = 28;
    const uint32_t nCount = vCount * tCount;
    const uint32_t sCount = lCount * nCount;
    size_t         low;
    size_t         high;

    if (composed == NULL || !c_unicode_is_scalar (starter) || !c_unicode_is_scalar (combining)) {
        return false;
    }
    if (starter >= lBase && starter < lBase + lCount && combining >= vBase && combining < vBase + vCount) {
        *composed = sBase + (starter - lBase) * nCount + (combining - vBase) * tCount;
        return true;
    }
    if (starter >= sBase && starter < sBase + sCount && (starter - sBase) % tCount == 0 && combining > tBase &&
        combining <= tBase + tCount - 1) {
        *composed = starter + combining - tBase;
        return true;
    }
    low = 0;
    high = sizeof (gsUnicodeCompositions) / sizeof (gsUnicodeCompositions[0]);
    while (low < high) {
        size_t                     middle = low + (high - low) / 2;
        const CUnicodeComposition* mapping = &gsUnicodeCompositions[middle];

        if (starter < mapping->first || (starter == mapping->first && combining < mapping->second)) {
            high = middle;
        } else if (starter > mapping->first || combining > mapping->second) {
            low = middle + 1;
        } else {
            *composed = mapping->composed;
            return true;
        }
    }
    return false;
}

CUnicodeScript c_unicode_script (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeScriptRanges) / sizeof (gsUnicodeScriptRanges[0]);

    while (low < high) {
        size_t                     middle = low + (high - low) / 2;
        const CUnicodeScriptRange* range = &gsUnicodeScriptRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return C_UNICODE_SCRIPT_UNKNOWN;
}

CUnicodeLineBreakClass c_unicode_line_break_class (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeLineBreakRanges) / sizeof (gsUnicodeLineBreakRanges[0]);

    while (low < high) {
        size_t                        middle = low + (high - low) / 2;
        const CUnicodeLineBreakRange* range = &gsUnicodeLineBreakRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return C_UNICODE_LINE_BREAK_XX;
}

CUnicodeEastAsianWidth c_unicode_east_asian_width (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeEastAsianWidthRanges) / sizeof (gsUnicodeEastAsianWidthRanges[0]);

    while (low < high) {
        size_t                             middle = low + (high - low) / 2;
        const CUnicodeEastAsianWidthRange* range = &gsUnicodeEastAsianWidthRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return C_UNICODE_EAST_ASIAN_WIDTH_N;
}

CUnicodeBidiClass c_unicode_bidi_class (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeBidiRanges) / sizeof (gsUnicodeBidiRanges[0]);

    while (low < high) {
        size_t                   middle = low + (high - low) / 2;
        const CUnicodeBidiRange* range = &gsUnicodeBidiRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return C_UNICODE_BIDI_L;
}

CUnicodeGraphemeBreakClass c_unicode_grapheme_break_class (uint32_t codePoint)
{
    size_t low;
    size_t high;

    if (codePoint >= 0x1100 && codePoint <= 0x115f) {
        return C_UNICODE_GRAPHEME_BREAK_L;
    }
    if (codePoint >= 0xa960 && codePoint <= 0xa97c) {
        return C_UNICODE_GRAPHEME_BREAK_L;
    }
    if (codePoint >= 0x1160 && codePoint <= 0x11a7) {
        return C_UNICODE_GRAPHEME_BREAK_V;
    }
    if (codePoint >= 0xd7b0 && codePoint <= 0xd7c6) {
        return C_UNICODE_GRAPHEME_BREAK_V;
    }
    if (codePoint >= 0x11a8 && codePoint <= 0x11ff) {
        return C_UNICODE_GRAPHEME_BREAK_T;
    }
    if (codePoint >= 0xd7cb && codePoint <= 0xd7fb) {
        return C_UNICODE_GRAPHEME_BREAK_T;
    }
    if (codePoint >= 0xac00 && codePoint <= 0xd7a3) {
        return (codePoint - 0xac00) % 28 == 0 ? C_UNICODE_GRAPHEME_BREAK_LV : C_UNICODE_GRAPHEME_BREAK_LVT;
    }

    low = 0;
    high = sizeof (gsUnicodeGraphemeBreakRanges) / sizeof (gsUnicodeGraphemeBreakRanges[0]);
    while (low < high) {
        size_t                            middle = low + (high - low) / 2;
        const CUnicodeGraphemeBreakRange* range = &gsUnicodeGraphemeBreakRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return C_UNICODE_GRAPHEME_BREAK_OTHER;
}

CUnicodeIndicConjunctBreakClass c_unicode_indic_conjunct_break_class (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeIndicConjunctBreakRanges) / sizeof (gsUnicodeIndicConjunctBreakRanges[0]);

    while (low < high) {
        size_t                                 middle = low + (high - low) / 2;
        const CUnicodeIndicConjunctBreakRange* range = &gsUnicodeIndicConjunctBreakRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return C_UNICODE_INDIC_CONJUNCT_BREAK_NONE;
}

CUnicodeWordBreakClass c_unicode_word_break_class (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeWordBreakRanges) / sizeof (gsUnicodeWordBreakRanges[0]);

    while (low < high) {
        size_t                        middle = low + (high - low) / 2;
        const CUnicodeWordBreakRange* range = &gsUnicodeWordBreakRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return C_UNICODE_WORD_BREAK_OTHER;
}

CUnicodeSentenceBreakClass c_unicode_sentence_break_class (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeSentenceBreakRanges) / sizeof (gsUnicodeSentenceBreakRanges[0]);

    while (low < high) {
        size_t                            middle = low + (high - low) / 2;
        const CUnicodeSentenceBreakRange* range = &gsUnicodeSentenceBreakRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return C_UNICODE_SENTENCE_BREAK_OTHER;
}

static bool c_unicode_normalization_compatibility (CUnicodeNormalizationForm form)
{
    return form == C_UNICODE_NORMALIZATION_NFKD || form == C_UNICODE_NORMALIZATION_NFKC;
}

static bool c_unicode_normalization_composition (CUnicodeNormalizationForm form)
{
    return form == C_UNICODE_NORMALIZATION_NFC || form == C_UNICODE_NORMALIZATION_NFKC;
}

int c_unicode_normalize (CStringView text, CUnicodeNormalizationForm form, char* buffer, size_t capacity,
                         size_t* required)
{
    uint32_t* codePoints = NULL;
    size_t    codePointCount = 0;
    size_t    normalizedCount = 0;
    size_t    decomposedCount = 0;
    size_t    inputOffset = 0;
    size_t    inputIndex;
    size_t    outputIndex;
    size_t    allocatedCount;
    size_t    requiredBytes = 0;
    size_t    starterIndex = SIZE_MAX;
    uint8_t   lastClass = 0;
    bool      compatibility;
    bool      composition;
    int       result = -1;

    if (required == NULL || (buffer == NULL && capacity != 0) || form > C_UNICODE_NORMALIZATION_NFKC ||
        (text.data == NULL && text.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &inputOffset) != 0) {
        return -1;
    }
    inputOffset = 0;
    while (inputOffset < text.size) {
        uint32_t codePoint;
        size_t   width;

        if (c_utf8_decode ((CStringView){text.data + inputOffset, text.size - inputOffset}, &codePoint, &width) != 0) {
            errno = EILSEQ;
            return -1;
        }
        ++codePointCount;
        inputOffset += width;
    }
    if (codePointCount > SIZE_MAX / 18) {
        errno = EOVERFLOW;
        return -1;
    }
    allocatedCount = codePointCount * 18;
    if (allocatedCount != 0) {
        codePoints = c_malloc_array (allocatedCount, sizeof (*codePoints));
        if (codePoints == NULL) {
            return -1;
        }
    }
    compatibility = c_unicode_normalization_compatibility (form);
    composition = c_unicode_normalization_composition (form);
    inputOffset = 0;
    while (inputOffset < text.size) {
        uint32_t codePoint;
        size_t   width;
        size_t   decompositionLength;

        (void)c_utf8_decode ((CStringView){text.data + inputOffset, text.size - inputOffset}, &codePoint, &width);
        decompositionLength = allocatedCount - normalizedCount;
        if (c_unicode_decompose (codePoint, compatibility, codePoints + normalizedCount, decompositionLength,
                                 &decompositionLength) != 0) {
            goto cleanup;
        }
        for (outputIndex = 0; outputIndex < decompositionLength; ++outputIndex) {
            size_t  position = normalizedCount++;
            uint8_t combiningClass;

            (void)outputIndex;
            combiningClass = c_unicode_combining_class (codePoints[position]);
            while (combiningClass != 0 && position > 0 &&
                   c_unicode_combining_class (codePoints[position - 1]) > combiningClass &&
                   c_unicode_combining_class (codePoints[position - 1]) != 0) {
                uint32_t previous = codePoints[position - 1];

                codePoints[position - 1] = codePoints[position];
                codePoints[position] = previous;
                --position;
            }
        }
        inputOffset += width;
    }
    decomposedCount = normalizedCount;
    if (composition) {
        normalizedCount = 0;
        starterIndex = SIZE_MAX;
        lastClass = 0;
        for (inputIndex = 0; inputIndex < decomposedCount; ++inputIndex) {
            uint32_t codePoint = codePoints[inputIndex];
            uint8_t  combiningClass = c_unicode_combining_class (codePoint);
            uint32_t composed;

            if (starterIndex != SIZE_MAX &&
                ((combiningClass != 0 && lastClass < combiningClass) || (codePoint >= 0x1161 && codePoint <= 0x11c2)) &&
                c_unicode_compose (codePoints[starterIndex], codePoint, &composed)) {
                codePoints[starterIndex] = composed;
                continue;
            }
            if (combiningClass == 0) {
                starterIndex = normalizedCount;
                lastClass = 0;
            } else {
                lastClass = combiningClass;
            }
            codePoints[normalizedCount++] = codePoint;
        }
    }
    for (inputIndex = 0; inputIndex < normalizedCount; ++inputIndex) {
        char     encoded[4];
        size_t   width;
        uint32_t codePoint = codePoints[inputIndex];

        if (c_utf8_encode (codePoint, encoded, sizeof (encoded), &width) != 0 || requiredBytes > SIZE_MAX - width) {
            errno = EOVERFLOW;
            goto cleanup;
        }
        requiredBytes += width;
    }
    *required = requiredBytes;
    if (capacity < requiredBytes) {
        errno = ERANGE;
        goto cleanup;
    }
    if (requiredBytes != 0 && buffer == NULL) {
        errno = EINVAL;
        goto cleanup;
    }
    outputIndex = 0;
    for (inputIndex = 0; inputIndex < normalizedCount; ++inputIndex) {
        size_t   width;
        uint32_t codePoint = codePoints[inputIndex];

        (void)c_utf8_encode (codePoint, buffer + outputIndex, capacity - outputIndex, &width);
        outputIndex += width;
    }
    result = 0;
cleanup:
    c_free (codePoints);
    return result;
}

static char* c_unicode_make_collate_key (CStringView text)
{
    char*    normalized;
    char*    result;
    size_t   normalizedSize;
    size_t   offset = 0;
    size_t   resultOffset = 0;
    size_t   inputWidth;
    size_t   outputWidth;
    uint32_t codePoint;

    if (c_unicode_normalize (text, C_UNICODE_NORMALIZATION_NFKD, NULL, 0, &normalizedSize) != 0 && errno != ERANGE)
        return NULL;
    normalized = c_malloc (normalizedSize == 0 ? 1 : normalizedSize);
    if (normalized == NULL)
        return NULL;
    if (c_unicode_normalize (text, C_UNICODE_NORMALIZATION_NFKD, normalized, normalizedSize, &normalizedSize) != 0) {
        c_free (normalized);
        return NULL;
    }
    result = c_malloc (normalizedSize + 1);
    if (result == NULL) {
        c_free (normalized);
        return NULL;
    }
    while (offset < normalizedSize) {
        if (c_utf8_decode ((CStringView){normalized + offset, normalizedSize - offset}, &codePoint, &inputWidth) != 0 ||
            c_utf8_encode (c_unicode_to_lowercase (codePoint), result + resultOffset, normalizedSize + 1 - resultOffset,
                           &outputWidth) != 0) {
            c_free (normalized);
            c_free (result);
            errno = EILSEQ;
            return NULL;
        }
        resultOffset += outputWidth;
        offset += inputWidth;
    }
    result[resultOffset] = '\0';
    c_free (normalized);
    return result;
}

int c_unicode_collate_key (CStringView text, char** key)
{
    char* result;
    if ((text.data == NULL && text.size != 0) || key == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_unicode_make_collate_key (text);
    if (result == NULL)
        return -1;
    *key = result;
    return 0;
}

int c_unicode_collate_compare (CStringView left, CStringView right)
{
    char* leftKey;
    char* rightKey;
    int   result;

    if ((left.data == NULL && left.size != 0) || (right.data == NULL && right.size != 0)) {
        errno = EINVAL;
        return 0;
    }
    leftKey = c_unicode_make_collate_key (left);
    rightKey = c_unicode_make_collate_key (right);
    if (leftKey == NULL || rightKey == NULL) {
        c_free (leftKey);
        c_free (rightKey);
        return 0;
    }
    result = strcmp (leftKey, rightKey);
    c_free (leftKey);
    c_free (rightKey);
    return result < 0 ? -1 : result > 0 ? 1 : 0;
}

static size_t c_unicode_decomposition_length (uint32_t codePoint, bool compatibility)
{
    const uint32_t               sBase = 0xac00;
    const uint32_t               sCount = 11172;
    const uint32_t               tCount = 28;
    const CUnicodeDecomposition* decomposition;
    size_t                       length = 0;
    size_t                       index;

    if (codePoint >= sBase && codePoint < sBase + sCount) {
        return (codePoint - sBase) % tCount == 0 ? 2 : 3;
    }
    decomposition = c_unicode_find_decomposition (codePoint);
    if (decomposition == NULL || (!compatibility && decomposition->compatibility != 0)) {
        return 1;
    }
    for (index = 0; index < decomposition->length; ++index) {
        length += c_unicode_decomposition_length (decomposition->values[index], compatibility);
    }
    return length;
}

static void c_unicode_decompose_into (uint32_t codePoint, bool compatibility, uint32_t* buffer, size_t* offset)
{
    const uint32_t               sBase = 0xac00;
    const uint32_t               lBase = 0x1100;
    const uint32_t               vBase = 0x1161;
    const uint32_t               tBase = 0x11a7;
    const uint32_t               vCount = 21;
    const uint32_t               tCount = 28;
    const CUnicodeDecomposition* decomposition;
    size_t                       index;

    if (codePoint >= sBase && codePoint < sBase + 11172) {
        uint32_t sIndex = codePoint - sBase;

        buffer[(*offset)++] = lBase + sIndex / (vCount * tCount);
        buffer[(*offset)++] = vBase + (sIndex % (vCount * tCount)) / tCount;
        if (sIndex % tCount != 0) {
            buffer[(*offset)++] = tBase + sIndex % tCount;
        }
        return;
    }
    decomposition = c_unicode_find_decomposition (codePoint);
    if (decomposition == NULL || (!compatibility && decomposition->compatibility != 0)) {
        buffer[(*offset)++] = codePoint;
        return;
    }
    for (index = 0; index < decomposition->length; ++index) {
        c_unicode_decompose_into (decomposition->values[index], compatibility, buffer, offset);
    }
}

static uint32_t c_unicode_map (uint32_t codePoint, const CUnicodeMapping* mappings, size_t mappingCount)
{
    size_t low = 0;
    size_t high = mappingCount;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (codePoint < mappings[middle].source) {
            high = middle;
        } else if (codePoint > mappings[middle].source) {
            low = middle + 1;
        } else {
            return mappings[middle].target;
        }
    }
    return codePoint;
}

uint32_t c_unicode_to_uppercase (uint32_t codePoint)
{
    return c_unicode_map (codePoint, gsUnicodeUppercaseMappings,
                          sizeof (gsUnicodeUppercaseMappings) / sizeof (gsUnicodeUppercaseMappings[0]));
}

uint32_t c_unicode_to_lowercase (uint32_t codePoint)
{
    return c_unicode_map (codePoint, gsUnicodeLowercaseMappings,
                          sizeof (gsUnicodeLowercaseMappings) / sizeof (gsUnicodeLowercaseMappings[0]));
}

uint32_t c_unicode_to_titlecase (uint32_t codePoint)
{
    return c_unicode_map (codePoint, gsUnicodeTitlecaseMappings,
                          sizeof (gsUnicodeTitlecaseMappings) / sizeof (gsUnicodeTitlecaseMappings[0]));
}

int c_unicode_decompose (uint32_t codePoint, bool compatibility, uint32_t* buffer, size_t capacity, size_t* required)
{
    size_t length;
    size_t offset = 0;

    if (!c_unicode_is_scalar (codePoint) || (buffer == NULL && capacity != 0) || required == NULL) {
        errno = EINVAL;
        return -1;
    }
    length = c_unicode_decomposition_length (codePoint, compatibility);
    *required = length;
    if (capacity < length) {
        errno = ERANGE;
        return -1;
    }
    if (buffer == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_unicode_decompose_into (codePoint, compatibility, buffer, &offset);
    return 0;
}

bool c_unicode_is_pattern_syntax (uint32_t codePoint)
{
    return c_unicode_range_contains (codePoint, gsUnicodePatternSyntaxRanges,
                                     sizeof (gsUnicodePatternSyntaxRanges) / sizeof (gsUnicodePatternSyntaxRanges[0]));
}

bool c_unicode_is_terminal_punctuation (uint32_t codePoint)
{
    return c_unicode_range_contains (codePoint, gsUnicodeTerminalPunctuationRanges,
                                     sizeof (gsUnicodeTerminalPunctuationRanges) /
                                         sizeof (gsUnicodeTerminalPunctuationRanges[0]));
}

bool c_unicode_is_other_math (uint32_t codePoint)
{
    return c_unicode_range_contains (codePoint, gsUnicodeOtherMathRanges,
                                     sizeof (gsUnicodeOtherMathRanges) / sizeof (gsUnicodeOtherMathRanges[0]));
}

bool c_unicode_is_other_alphabetic (uint32_t codePoint)
{
    return c_unicode_range_contains (codePoint, gsUnicodeOtherAlphabeticRanges,
                                     sizeof (gsUnicodeOtherAlphabeticRanges) /
                                         sizeof (gsUnicodeOtherAlphabeticRanges[0]));
}

bool c_unicode_is_diacritic (uint32_t codePoint)
{
    return c_unicode_range_contains (codePoint, gsUnicodeDiacriticRanges,
                                     sizeof (gsUnicodeDiacriticRanges) / sizeof (gsUnicodeDiacriticRanges[0]));
}

uint8_t c_unicode_combining_class (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = sizeof (gsUnicodeCombiningClassRanges) / sizeof (gsUnicodeCombiningClassRanges[0]);

    while (low < high) {
        size_t                             middle = low + (high - low) / 2;
        const CUnicodeCombiningClassRange* range = &gsUnicodeCombiningClassRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->value;
        }
    }
    return 0;
}

CUnicodeCategory c_unicode_category (uint32_t codePoint)
{
    size_t low = 0;
    size_t high = gsUnicodeCategoryRangeCount;

    while (low < high) {
        size_t                       middle = low + (high - low) / 2;
        const CUnicodeCategoryRange* range = &gsUnicodeCategoryRanges[middle];

        if (codePoint < range->start) {
            high = middle;
        } else if (codePoint > range->end) {
            low = middle + 1;
        } else {
            return range->category;
        }
    }
    return C_UNICODE_CATEGORY_Cn;
}

static const CUnicodeRange gsUnicodeDecimalRanges[] = {
    {0x0030, 0x0039},   {0x0660, 0x0669},   {0x06f0, 0x06f9},   {0x07c0, 0x07c9},   {0x0966, 0x096f},
    {0x09e6, 0x09ef},   {0x0a66, 0x0a6f},   {0x0ae6, 0x0aef},   {0x0b66, 0x0b6f},   {0x0be6, 0x0bef},
    {0x0c66, 0x0c6f},   {0x0ce6, 0x0cef},   {0x0d66, 0x0d6f},   {0x0de6, 0x0def},   {0x0e50, 0x0e59},
    {0x0ed0, 0x0ed9},   {0x0f20, 0x0f29},   {0x1040, 0x1049},   {0x1090, 0x1099},   {0x17e0, 0x17e9},
    {0x1810, 0x1819},   {0x1946, 0x194f},   {0x19d0, 0x19d9},   {0x1a80, 0x1a89},   {0x1a90, 0x1a99},
    {0x1b50, 0x1b59},   {0x1bb0, 0x1bb9},   {0x1c40, 0x1c49},   {0x1c50, 0x1c59},   {0xa620, 0xa629},
    {0xa8d0, 0xa8d9},   {0xa900, 0xa909},   {0xa9d0, 0xa9d9},   {0xa9f0, 0xa9f9},   {0xaa50, 0xaa59},
    {0xabf0, 0xabf9},   {0xff10, 0xff19},   {0x104a0, 0x104a9}, {0x10d30, 0x10d39}, {0x10d40, 0x10d49},
    {0x11066, 0x1106f}, {0x110f0, 0x110f9}, {0x11136, 0x1113f}, {0x111d0, 0x111d9}, {0x112f0, 0x112f9},
    {0x11450, 0x11459}, {0x114d0, 0x114d9}, {0x11650, 0x11659}, {0x116c0, 0x116c9}, {0x116d0, 0x116e3},
    {0x11730, 0x11739}, {0x118e0, 0x118e9}, {0x11950, 0x11959}, {0x11bf0, 0x11bf9}, {0x11c50, 0x11c59},
    {0x11d50, 0x11d59}, {0x11da0, 0x11da9}, {0x11de0, 0x11de9}, {0x11f50, 0x11f59}, {0x16130, 0x16139},
    {0x16a60, 0x16a69}, {0x16ac0, 0x16ac9}, {0x16b50, 0x16b59}, {0x16d70, 0x16d79}, {0x1ccf0, 0x1ccf9},
    {0x1d7ce, 0x1d7ff}, {0x1e140, 0x1e149}, {0x1e2f0, 0x1e2f9}, {0x1e4f0, 0x1e4f9}, {0x1e5f1, 0x1e5fa},
    {0x1e950, 0x1e959}, {0x1fbf0, 0x1fbf9},
};

static const CUnicodeRange gsUnicodeDefaultIgnorableRanges[] = {
    {0x00ad, 0x00ad},   {0x034f, 0x034f},   {0x061c, 0x061c},   {0x115f, 0x1160},   {0x17b4, 0x17b5},
    {0x180b, 0x180d},   {0x180e, 0x180e},   {0x180f, 0x180f},   {0x200b, 0x200f},   {0x202a, 0x202e},
    {0x2060, 0x2064},   {0x2065, 0x2065},   {0x2066, 0x206f},   {0x3164, 0x3164},   {0xfe00, 0xfe0f},
    {0xfeff, 0xfeff},   {0xffa0, 0xffa0},   {0xfff0, 0xfff8},   {0x1bca0, 0x1bca3}, {0x1d173, 0x1d17a},
    {0xe0000, 0xe0000}, {0xe0001, 0xe0001}, {0xe0002, 0xe001f}, {0xe0020, 0xe007f}, {0xe0080, 0xe00ff},
    {0xe0100, 0xe01ef}, {0xe01f0, 0xe0fff},
};

bool c_unicode_is_scalar (uint32_t codePoint)
{
    return codePoint <= 0x10ffff && (codePoint < 0xd800 || codePoint > 0xdfff);
}

bool c_unicode_is_noncharacter (uint32_t codePoint)
{
    return codePoint <= 0x10ffff && ((codePoint >= 0xfdd0 && codePoint <= 0xfdef) || (codePoint & 0xffff) >= 0xfffe);
}

bool c_unicode_is_whitespace (uint32_t codePoint)
{
    return (codePoint >= 0x0009 && codePoint <= 0x000d) || codePoint == 0x0020 || codePoint == 0x0085 ||
           codePoint == 0x00a0 || codePoint == 0x1680 || (codePoint >= 0x2000 && codePoint <= 0x200a) ||
           codePoint == 0x2028 || codePoint == 0x2029 || codePoint == 0x202f || codePoint == 0x205f ||
           codePoint == 0x3000;
}

bool c_unicode_is_pattern_whitespace (uint32_t codePoint)
{
    return (codePoint >= 0x0009 && codePoint <= 0x000d) || codePoint == 0x0020 || codePoint == 0x0085 ||
           (codePoint >= 0x200e && codePoint <= 0x200f) || codePoint == 0x2028 || codePoint == 0x2029;
}

bool c_unicode_is_bidi_control (uint32_t codePoint)
{
    return codePoint == 0x061c || (codePoint >= 0x200e && codePoint <= 0x200f) ||
           (codePoint >= 0x202a && codePoint <= 0x202e) || (codePoint >= 0x2066 && codePoint <= 0x2069);
}

bool c_unicode_is_deprecated (uint32_t codePoint)
{
    return codePoint == 0x0149 || codePoint == 0x0673 || codePoint == 0x0f77 || codePoint == 0x0f79 ||
           (codePoint >= 0x17a3 && codePoint <= 0x17a4) || (codePoint >= 0x206a && codePoint <= 0x206f) ||
           codePoint == 0x2329 || codePoint == 0x232a || codePoint == 0xe0001;
}

bool c_unicode_is_logical_order_exception (uint32_t codePoint)
{
    return (codePoint >= 0x0e40 && codePoint <= 0x0e44) || (codePoint >= 0x0ec0 && codePoint <= 0x0ec4) ||
           (codePoint >= 0x19b5 && codePoint <= 0x19b7) || codePoint == 0x19ba ||
           (codePoint >= 0xaab5 && codePoint <= 0xaab6) || codePoint == 0xaab9 ||
           (codePoint >= 0xaabb && codePoint <= 0xaabc);
}

bool c_unicode_is_prepended_concatenation_mark (uint32_t codePoint)
{
    return (codePoint >= 0x0600 && codePoint <= 0x0605) || codePoint == 0x06dd || codePoint == 0x070f ||
           (codePoint >= 0x0890 && codePoint <= 0x0891) || codePoint == 0x08e2 || codePoint == 0x110bd ||
           codePoint == 0x110cd;
}

bool c_unicode_is_hex_digit (uint32_t codePoint)
{
    return (codePoint >= 0x0030 && codePoint <= 0x0039) || (codePoint >= 0x0041 && codePoint <= 0x0046) ||
           (codePoint >= 0x0061 && codePoint <= 0x0066) || (codePoint >= 0xff10 && codePoint <= 0xff19) ||
           (codePoint >= 0xff21 && codePoint <= 0xff26) || (codePoint >= 0xff41 && codePoint <= 0xff46);
}

bool c_unicode_is_regional_indicator (uint32_t codePoint)
{
    return codePoint >= 0x1f1e6 && codePoint <= 0x1f1ff;
}

bool c_unicode_is_unified_ideograph (uint32_t codePoint)
{
    return (codePoint >= 0x3400 && codePoint <= 0x4dbf) || (codePoint >= 0x4e00 && codePoint <= 0x9fff) ||
           (codePoint >= 0xfa0e && codePoint <= 0xfa0f) || codePoint == 0xfa11 ||
           (codePoint >= 0xfa13 && codePoint <= 0xfa14) || codePoint == 0xfa1f || codePoint == 0xfa21 ||
           (codePoint >= 0xfa23 && codePoint <= 0xfa24) || (codePoint >= 0xfa27 && codePoint <= 0xfa29) ||
           (codePoint >= 0x20000 && codePoint <= 0x2a6df) || (codePoint >= 0x2a700 && codePoint <= 0x2b81d) ||
           (codePoint >= 0x2b820 && codePoint <= 0x2cead) || (codePoint >= 0x2ceb0 && codePoint <= 0x2ebe0) ||
           (codePoint >= 0x2ebf0 && codePoint <= 0x2ee5d) || (codePoint >= 0x30000 && codePoint <= 0x3134a) ||
           (codePoint >= 0x31350 && codePoint <= 0x33479);
}

bool c_unicode_is_radical (uint32_t codePoint)
{
    return (codePoint >= 0x2e80 && codePoint <= 0x2e99) || (codePoint >= 0x2e9b && codePoint <= 0x2ef3) ||
           (codePoint >= 0x2f00 && codePoint <= 0x2fd5);
}

bool c_unicode_is_ideographic (uint32_t codePoint)
{
    return codePoint == 0x3006 || codePoint == 0x3007 || (codePoint >= 0x3021 && codePoint <= 0x3029) ||
           (codePoint >= 0x3038 && codePoint <= 0x303a) || (codePoint >= 0x3400 && codePoint <= 0x4dbf) ||
           (codePoint >= 0x4e00 && codePoint <= 0x9fff) || (codePoint >= 0xf900 && codePoint <= 0xfa6d) ||
           (codePoint >= 0xfa70 && codePoint <= 0xfad9) || codePoint == 0x16fe4 ||
           (codePoint >= 0x16ff2 && codePoint <= 0x16ff6) || (codePoint >= 0x17000 && codePoint <= 0x18cd5) ||
           (codePoint >= 0x18cff && codePoint <= 0x18d1e) || (codePoint >= 0x18d80 && codePoint <= 0x18df2) ||
           (codePoint >= 0x1b170 && codePoint <= 0x1b2fb) || (codePoint >= 0x20000 && codePoint <= 0x2a6df) ||
           (codePoint >= 0x2a700 && codePoint <= 0x2b81d) || (codePoint >= 0x2b820 && codePoint <= 0x2cead) ||
           (codePoint >= 0x2ceb0 && codePoint <= 0x2ebe0) || (codePoint >= 0x2ebf0 && codePoint <= 0x2ee5d) ||
           (codePoint >= 0x2f800 && codePoint <= 0x2fa1d) || (codePoint >= 0x30000 && codePoint <= 0x3134a) ||
           (codePoint >= 0x31350 && codePoint <= 0x33479);
}

bool c_unicode_is_dash (uint32_t codePoint)
{
    return codePoint == 0x002d || codePoint == 0x058a || codePoint == 0x05be || codePoint == 0x1400 ||
           codePoint == 0x1806 || (codePoint >= 0x2010 && codePoint <= 0x2015) || codePoint == 0x2053 ||
           codePoint == 0x207b || codePoint == 0x208b || codePoint == 0x2212 || codePoint == 0x2e17 ||
           codePoint == 0x2e1a || (codePoint >= 0x2e3a && codePoint <= 0x2e3b) || codePoint == 0x2e40 ||
           codePoint == 0x2e5d || codePoint == 0x301c || codePoint == 0x3030 || codePoint == 0x30a0 ||
           (codePoint >= 0xfe31 && codePoint <= 0xfe32) || codePoint == 0xfe58 || codePoint == 0xfe63 ||
           codePoint == 0xff0d || codePoint == 0x10d6e || codePoint == 0x10ead;
}

bool c_unicode_is_ascii_hex_digit (uint32_t codePoint)
{
    return (codePoint >= 0x0030 && codePoint <= 0x0039) || (codePoint >= 0x0041 && codePoint <= 0x0046) ||
           (codePoint >= 0x0061 && codePoint <= 0x0066);
}

bool c_unicode_is_hyphen (uint32_t codePoint)
{
    return codePoint == 0x002d || codePoint == 0x00ad || codePoint == 0x058a || codePoint == 0x1806 ||
           (codePoint >= 0x2010 && codePoint <= 0x2011) || codePoint == 0x2e17 || codePoint == 0x30fb ||
           codePoint == 0xfe63 || codePoint == 0xff0d || codePoint == 0xff65;
}

bool c_unicode_is_quotation_mark (uint32_t codePoint)
{
    return codePoint == 0x0022 || codePoint == 0x0027 || codePoint == 0x00ab || codePoint == 0x00bb ||
           (codePoint >= 0x2018 && codePoint <= 0x201f) || codePoint == 0x2039 || codePoint == 0x203a ||
           codePoint == 0x2e42 || (codePoint >= 0x300c && codePoint <= 0x300f) || codePoint == 0x301d ||
           (codePoint >= 0x301e && codePoint <= 0x301f) || (codePoint >= 0xfe41 && codePoint <= 0xfe44) ||
           codePoint == 0xff02 || codePoint == 0xff07 || (codePoint >= 0xff62 && codePoint <= 0xff63);
}

bool c_unicode_is_modifier_combining_mark (uint32_t codePoint)
{
    return (codePoint >= 0x0654 && codePoint <= 0x0655) || codePoint == 0x0658 || codePoint == 0x06dc ||
           codePoint == 0x06e3 || (codePoint >= 0x06e7 && codePoint <= 0x06e8) ||
           (codePoint >= 0x08ca && codePoint <= 0x08cb) || (codePoint >= 0x08cd && codePoint <= 0x08cf) ||
           codePoint == 0x08d3 || codePoint == 0x08f3;
}

bool c_unicode_is_other_id_start (uint32_t codePoint)
{
    return (codePoint >= 0x1885 && codePoint <= 0x1886) || codePoint == 0x2118 || codePoint == 0x212e ||
           (codePoint >= 0x309b && codePoint <= 0x309c);
}

bool c_unicode_is_other_id_continue (uint32_t codePoint)
{
    return codePoint == 0x00b7 || codePoint == 0x0387 || (codePoint >= 0x1369 && codePoint <= 0x1371) ||
           codePoint == 0x19da || (codePoint >= 0x200c && codePoint <= 0x200d) || codePoint == 0x30fb ||
           codePoint == 0xff65;
}

bool c_unicode_is_other_default_ignorable (uint32_t codePoint)
{
    return codePoint == 0x034f || (codePoint >= 0x115f && codePoint <= 0x1160) ||
           (codePoint >= 0x17b4 && codePoint <= 0x17b5) || codePoint == 0x2065 || codePoint == 0x3164 ||
           codePoint == 0xffa0 || (codePoint >= 0xfff0 && codePoint <= 0xfff8) || codePoint == 0xe0000 ||
           (codePoint >= 0xe0002 && codePoint <= 0xe001f) || (codePoint >= 0xe0080 && codePoint <= 0xe00ff) ||
           (codePoint >= 0xe01f0 && codePoint <= 0xe0fff);
}

bool c_unicode_is_ids_binary_operator (uint32_t codePoint)
{
    return (codePoint >= 0x2ff0 && codePoint <= 0x2ff1) || (codePoint >= 0x2ff4 && codePoint <= 0x2ffd) ||
           codePoint == 0x31ef;
}

bool c_unicode_is_ids_trinary_operator (uint32_t codePoint)
{
    return (codePoint >= 0x2ff2 && codePoint <= 0x2ff3);
}

bool c_unicode_is_ids_unary_operator (uint32_t codePoint)
{
    return codePoint >= 0x2ffe && codePoint <= 0x2fff;
}

bool c_unicode_is_other_uppercase (uint32_t codePoint)
{
    return (codePoint >= 0x2160 && codePoint <= 0x216f) || (codePoint >= 0x24b6 && codePoint <= 0x24cf) ||
           (codePoint >= 0x1f130 && codePoint <= 0x1f149) || (codePoint >= 0x1f150 && codePoint <= 0x1f169) ||
           (codePoint >= 0x1f170 && codePoint <= 0x1f189);
}

bool c_unicode_is_other_lowercase (uint32_t codePoint)
{
    return codePoint == 0x00aa || codePoint == 0x00ba || (codePoint >= 0x02b0 && codePoint <= 0x02b8) ||
           (codePoint >= 0x02c0 && codePoint <= 0x02c1) || (codePoint >= 0x02e0 && codePoint <= 0x02e4) ||
           codePoint == 0x0345 || codePoint == 0x037a || codePoint == 0x10fc ||
           (codePoint >= 0x1d2c && codePoint <= 0x1d6a) || codePoint == 0x1d78 ||
           (codePoint >= 0x1d9b && codePoint <= 0x1dbf) || codePoint == 0x2071 || codePoint == 0x207f ||
           (codePoint >= 0x2090 && codePoint <= 0x209c) || (codePoint >= 0x2170 && codePoint <= 0x217f) ||
           (codePoint >= 0x24d0 && codePoint <= 0x24e9) || (codePoint >= 0x2c7c && codePoint <= 0x2c7d) ||
           (codePoint >= 0xa69c && codePoint <= 0xa69d) || codePoint == 0xa770 ||
           (codePoint >= 0xa7f1 && codePoint <= 0xa7f4) || (codePoint >= 0xa7f8 && codePoint <= 0xa7f9) ||
           (codePoint >= 0xab5c && codePoint <= 0xab5f) || codePoint == 0xab69 || codePoint == 0x10780 ||
           (codePoint >= 0x10783 && codePoint <= 0x10785) || (codePoint >= 0x10787 && codePoint <= 0x107b0) ||
           (codePoint >= 0x107b2 && codePoint <= 0x107ba) || (codePoint >= 0x1e030 && codePoint <= 0x1e06d);
}

bool c_unicode_is_soft_dotted (uint32_t codePoint)
{
    return (codePoint >= 0x0069 && codePoint <= 0x006a) || codePoint == 0x012f || codePoint == 0x0249 ||
           codePoint == 0x0268 || codePoint == 0x029d || codePoint == 0x02b2 || codePoint == 0x03f3 ||
           codePoint == 0x0456 || codePoint == 0x0458 || codePoint == 0x1d62 || codePoint == 0x1d96 ||
           codePoint == 0x1da4 || codePoint == 0x1da8 || codePoint == 0x1e2d || codePoint == 0x1ecb ||
           codePoint == 0x2071 || (codePoint >= 0x2148 && codePoint <= 0x2149) || codePoint == 0x2c7c ||
           (codePoint >= 0x1d422 && codePoint <= 0x1d423) || (codePoint >= 0x1d456 && codePoint <= 0x1d457) ||
           (codePoint >= 0x1d48a && codePoint <= 0x1d48b) || (codePoint >= 0x1d4be && codePoint <= 0x1d4bf) ||
           (codePoint >= 0x1d4f2 && codePoint <= 0x1d4f3) || (codePoint >= 0x1d526 && codePoint <= 0x1d527) ||
           (codePoint >= 0x1d55a && codePoint <= 0x1d55b) || (codePoint >= 0x1d58e && codePoint <= 0x1d58f) ||
           (codePoint >= 0x1d5c2 && codePoint <= 0x1d5c3) || (codePoint >= 0x1d5f6 && codePoint <= 0x1d5f7) ||
           (codePoint >= 0x1d62a && codePoint <= 0x1d62b) || (codePoint >= 0x1d65e && codePoint <= 0x1d65f) ||
           (codePoint >= 0x1d692 && codePoint <= 0x1d693) || codePoint == 0x1df1a ||
           (codePoint >= 0x1e04c && codePoint <= 0x1e04d) || codePoint == 0x1e068;
}

bool c_unicode_is_extended_pictographic (uint32_t codePoint)
{
    return c_unicode_range_contains (codePoint, gsUnicodeExtendedPictographicRanges,
                                     sizeof (gsUnicodeExtendedPictographicRanges) /
                                         sizeof (gsUnicodeExtendedPictographicRanges[0]));
}

bool c_unicode_is_id_compat_math_start (uint32_t codePoint)
{
    return codePoint == 0x2202 || codePoint == 0x2207 || codePoint == 0x221e || codePoint == 0x1d6c1 ||
           codePoint == 0x1d6db || codePoint == 0x1d6fb || codePoint == 0x1d715 || codePoint == 0x1d735 ||
           codePoint == 0x1d74f || codePoint == 0x1d76f || codePoint == 0x1d789 || codePoint == 0x1d7a9 ||
           codePoint == 0x1d7c3;
}

bool c_unicode_is_id_compat_math_continue (uint32_t codePoint)
{
    return (codePoint >= 0x00b2 && codePoint <= 0x00b3) || codePoint == 0x00b9 || codePoint == 0x2070 ||
           (codePoint >= 0x2074 && codePoint <= 0x2079) || (codePoint >= 0x207a && codePoint <= 0x207e) ||
           (codePoint >= 0x2080 && codePoint <= 0x208e) || codePoint == 0x2202 || codePoint == 0x2207 ||
           codePoint == 0x221e || codePoint == 0x1d6c1 || codePoint == 0x1d6db || codePoint == 0x1d6fb ||
           codePoint == 0x1d715 || codePoint == 0x1d735 || codePoint == 0x1d74f || codePoint == 0x1d76f ||
           codePoint == 0x1d789 || codePoint == 0x1d7a9 || codePoint == 0x1d7c3;
}

bool c_unicode_is_extender (uint32_t codePoint)
{
    return codePoint == 0x00b7 || (codePoint >= 0x02d0 && codePoint <= 0x02d1) || codePoint == 0x0640 ||
           codePoint == 0x07fa || codePoint == 0x0a71 || codePoint == 0x0afb || codePoint == 0x0b55 ||
           codePoint == 0x0e46 || codePoint == 0x0ec6 || codePoint == 0x180a || codePoint == 0x1843 ||
           codePoint == 0x1aa7 || codePoint == 0x1c36 || codePoint == 0x1c7b || codePoint == 0x3005 ||
           (codePoint >= 0x3031 && codePoint <= 0x3035) || (codePoint >= 0x309d && codePoint <= 0x309e) ||
           (codePoint >= 0x30fc && codePoint <= 0x30fe) || codePoint == 0xa015 || codePoint == 0xa60c ||
           codePoint == 0xa9cf || codePoint == 0xa9e6 || codePoint == 0xaa70 || codePoint == 0xaadd ||
           (codePoint >= 0xaaf3 && codePoint <= 0xaaf4) || codePoint == 0xff70 ||
           (codePoint >= 0x10781 && codePoint <= 0x10782) || codePoint == 0x10d4e || codePoint == 0x10d6a ||
           codePoint == 0x10d6f || codePoint == 0x11237 || codePoint == 0x1135d || codePoint == 0x113d2 ||
           codePoint == 0x113d3 || (codePoint >= 0x115c6 && codePoint <= 0x115c8) || codePoint == 0x11a98 ||
           codePoint == 0x11dd9 || (codePoint >= 0x16b42 && codePoint <= 0x16b43) ||
           (codePoint >= 0x16fe0 && codePoint <= 0x16fe1) || codePoint == 0x16fe3 ||
           (codePoint >= 0x16ff2 && codePoint <= 0x16ff3) || (codePoint >= 0x1e13c && codePoint <= 0x1e13d) ||
           codePoint == 0x1e5ef || (codePoint >= 0x1e944 && codePoint <= 0x1e946);
}

bool c_unicode_is_other_grapheme_extend (uint32_t codePoint)
{
    return codePoint == 0x09be || codePoint == 0x09d7 || codePoint == 0x0b3e || codePoint == 0x0b57 ||
           codePoint == 0x0bbe || codePoint == 0x0bd7 || codePoint == 0x0cc0 || codePoint == 0x0cc2 ||
           (codePoint >= 0x0cc7 && codePoint <= 0x0cc8) || (codePoint >= 0x0cca && codePoint <= 0x0ccb) ||
           (codePoint >= 0x0cd5 && codePoint <= 0x0cd6) || codePoint == 0x0d3e || codePoint == 0x0d57 ||
           codePoint == 0x0dcf || codePoint == 0x0ddf || codePoint == 0x1715 || codePoint == 0x1734 ||
           codePoint == 0x1b35 || codePoint == 0x1b3b || codePoint == 0x1b3d ||
           (codePoint >= 0x1b43 && codePoint <= 0x1b44) || codePoint == 0x1baa ||
           (codePoint >= 0x1bf2 && codePoint <= 0x1bf3) || codePoint == 0x200c ||
           (codePoint >= 0x302e && codePoint <= 0x302f) || codePoint == 0xa953 || codePoint == 0xa9c0 ||
           (codePoint >= 0xff9e && codePoint <= 0xff9f) || codePoint == 0x111c0 || codePoint == 0x11235 ||
           codePoint == 0x1133e || codePoint == 0x1134d || codePoint == 0x11357 || codePoint == 0x113b8 ||
           codePoint == 0x113c2 || codePoint == 0x113c5 || (codePoint >= 0x113c7 && codePoint <= 0x113c9) ||
           codePoint == 0x113cf || codePoint == 0x114b0 || codePoint == 0x114bd || codePoint == 0x115af ||
           codePoint == 0x116b6 || codePoint == 0x11930 || codePoint == 0x1193d || codePoint == 0x11f41 ||
           (codePoint >= 0x16ff0 && codePoint <= 0x16ff1) || (codePoint >= 0x1d165 && codePoint <= 0x1d166) ||
           (codePoint >= 0x1d16d && codePoint <= 0x1d172) || (codePoint >= 0xe0020 && codePoint <= 0xe007f);
}

bool c_unicode_is_sentence_terminal (uint32_t codePoint)
{
    return codePoint == 0x0021 || codePoint == 0x002e || codePoint == 0x003f || codePoint == 0x0589 ||
           (codePoint >= 0x061d && codePoint <= 0x061f) || codePoint == 0x06d4 ||
           (codePoint >= 0x0700 && codePoint <= 0x0702) || codePoint == 0x07f9 || codePoint == 0x0837 ||
           codePoint == 0x0839 || (codePoint >= 0x083d && codePoint <= 0x083e) ||
           (codePoint >= 0x0964 && codePoint <= 0x0965) || (codePoint >= 0x104a && codePoint <= 0x104b) ||
           codePoint == 0x1362 || (codePoint >= 0x1367 && codePoint <= 0x1368) || codePoint == 0x166e ||
           (codePoint >= 0x1735 && codePoint <= 0x1736) || (codePoint >= 0x17d4 && codePoint <= 0x17d5) ||
           codePoint == 0x1803 || codePoint == 0x1809 || (codePoint >= 0x1944 && codePoint <= 0x1945) ||
           (codePoint >= 0x1aa8 && codePoint <= 0x1aab) || (codePoint >= 0x1b4e && codePoint <= 0x1b4f) ||
           (codePoint >= 0x1b5a && codePoint <= 0x1b5b) || (codePoint >= 0x1b5e && codePoint <= 0x1b5f) ||
           (codePoint >= 0x1b7d && codePoint <= 0x1b7f) || (codePoint >= 0x1c3b && codePoint <= 0x1c3c) ||
           (codePoint >= 0x1c7e && codePoint <= 0x1c7f) || codePoint == 0x2024 ||
           (codePoint >= 0x203c && codePoint <= 0x203d) || (codePoint >= 0x2047 && codePoint <= 0x2049) ||
           (codePoint >= 0x2cf9 && codePoint <= 0x2cfb) || codePoint == 0x2e2e || codePoint == 0x2e3c ||
           (codePoint >= 0x2e53 && codePoint <= 0x2e54) || codePoint == 0x3002 || codePoint == 0xa4ff ||
           (codePoint >= 0xa60e && codePoint <= 0xa60f) || codePoint == 0xa6f3 || codePoint == 0xa6f7 ||
           (codePoint >= 0xa876 && codePoint <= 0xa877) || (codePoint >= 0xa8ce && codePoint <= 0xa8cf) ||
           codePoint == 0xa92f || (codePoint >= 0xa9c8 && codePoint <= 0xa9c9) ||
           (codePoint >= 0xaa5d && codePoint <= 0xaa5f) || (codePoint >= 0xaaf0 && codePoint <= 0xaaf1) ||
           codePoint == 0xabeb || codePoint == 0xfe12 || (codePoint >= 0xfe15 && codePoint <= 0xfe16) ||
           codePoint == 0xfe52 || (codePoint >= 0xfe56 && codePoint <= 0xfe57) || codePoint == 0xff01 ||
           codePoint == 0xff0e || codePoint == 0xff1f || codePoint == 0xff61 ||
           (codePoint >= 0x10a56 && codePoint <= 0x10a57) || (codePoint >= 0x10f55 && codePoint <= 0x10f59) ||
           (codePoint >= 0x10f86 && codePoint <= 0x10f89) || (codePoint >= 0x11047 && codePoint <= 0x11048) ||
           (codePoint >= 0x110be && codePoint <= 0x110c1) || (codePoint >= 0x11141 && codePoint <= 0x11143) ||
           (codePoint >= 0x111c5 && codePoint <= 0x111c6) || codePoint == 0x111cd ||
           (codePoint >= 0x111de && codePoint <= 0x111df) || (codePoint >= 0x11238 && codePoint <= 0x11239) ||
           (codePoint >= 0x1123b && codePoint <= 0x1123c) || codePoint == 0x112a9 ||
           (codePoint >= 0x113d4 && codePoint <= 0x113d5) || (codePoint >= 0x1144b && codePoint <= 0x1144c) ||
           (codePoint >= 0x115c2 && codePoint <= 0x115c3) || (codePoint >= 0x115c9 && codePoint <= 0x115d7) ||
           (codePoint >= 0x11641 && codePoint <= 0x11642) || (codePoint >= 0x1173c && codePoint <= 0x1173e) ||
           codePoint == 0x11944 || codePoint == 0x11946 || (codePoint >= 0x11a42 && codePoint <= 0x11a43) ||
           (codePoint >= 0x11a9b && codePoint <= 0x11a9c) || (codePoint >= 0x11c41 && codePoint <= 0x11c42) ||
           (codePoint >= 0x11ef7 && codePoint <= 0x11ef8) || (codePoint >= 0x11f43 && codePoint <= 0x11f44) ||
           (codePoint >= 0x16a6e && codePoint <= 0x16a6f) || codePoint == 0x16af5 ||
           (codePoint >= 0x16b37 && codePoint <= 0x16b38) || codePoint == 0x16b44 ||
           (codePoint >= 0x16d6e && codePoint <= 0x16d6f) || codePoint == 0x16e98 || codePoint == 0x1bc9f ||
           codePoint == 0x1da88;
}

bool c_unicode_is_control (uint32_t codePoint)
{
    return codePoint <= 0x001f || (codePoint >= 0x007f && codePoint <= 0x009f);
}

bool c_unicode_is_format (uint32_t codePoint)
{
    return codePoint == 0x00ad || (codePoint >= 0x0600 && codePoint <= 0x0605) || codePoint == 0x061c ||
           codePoint == 0x06dd || codePoint == 0x070f || (codePoint >= 0x0890 && codePoint <= 0x0891) ||
           codePoint == 0x08e2 || codePoint == 0x180e || (codePoint >= 0x200b && codePoint <= 0x200f) ||
           (codePoint >= 0x202a && codePoint <= 0x202e) || (codePoint >= 0x2060 && codePoint <= 0x2064) ||
           (codePoint >= 0x2066 && codePoint <= 0x206f) || codePoint == 0xfeff ||
           (codePoint >= 0xfff9 && codePoint <= 0xfffb) || codePoint == 0xe0001 ||
           (codePoint >= 0xe0020 && codePoint <= 0xe007f) || (codePoint >= 0xe0100 && codePoint <= 0xe01ef);
}

bool c_unicode_is_private_use (uint32_t codePoint)
{
    return (codePoint >= 0xe000 && codePoint <= 0xf8ff) || (codePoint >= 0xf0000 && codePoint <= 0xffffd) ||
           (codePoint >= 0x100000 && codePoint <= 0x10fffd);
}

bool c_unicode_get_digit_value (uint32_t codePoint, uint32_t* value)
{
    size_t index;

    if (value == NULL) {
        return false;
    }
    for (index = 0; index < sizeof (gsUnicodeDecimalRanges) / sizeof (gsUnicodeDecimalRanges[0]); ++index) {
        if (codePoint >= gsUnicodeDecimalRanges[index].start && codePoint <= gsUnicodeDecimalRanges[index].end) {
            *value = codePoint - gsUnicodeDecimalRanges[index].start;
            return true;
        }
    }
    return false;
}

bool c_unicode_is_line_break (uint32_t codePoint)
{
    return (codePoint >= 0x000a && codePoint <= 0x000d) || codePoint == 0x0085 || codePoint == 0x2028 ||
           codePoint == 0x2029;
}

bool c_unicode_is_variation_selector (uint32_t codePoint)
{
    return (codePoint >= 0xfe00 && codePoint <= 0xfe0f) || (codePoint >= 0xe0100 && codePoint <= 0xe01ef);
}

bool c_unicode_is_join_control (uint32_t codePoint)
{
    return codePoint == 0x200c || codePoint == 0x200d;
}

bool c_unicode_is_default_ignorable (uint32_t codePoint)
{
    size_t index;

    for (index = 0; index < sizeof (gsUnicodeDefaultIgnorableRanges) / sizeof (gsUnicodeDefaultIgnorableRanges[0]);
         ++index) {
        if (codePoint >= gsUnicodeDefaultIgnorableRanges[index].start &&
            codePoint <= gsUnicodeDefaultIgnorableRanges[index].end) {
            return true;
        }
    }
    return false;
}
