#include "utf8.h"

#include <clib/unicode.h>

#include <errno.h>
#include <string.h>

static bool c_utf8_continuation (unsigned char value)
{
    return value >= 0x80 && value <= 0xbf;
}

static int c_utf8_decode_at (const unsigned char* data, size_t size, uint32_t* codePoint, size_t* width)
{
    unsigned char first;
    unsigned char second;

    if (size == 0) {
        return -1;
    }
    first = data[0];
    if (first <= 0x7f) {
        *codePoint = first;
        *width = 1;
        return 0;
    }
    if (first >= 0xc2 && first <= 0xdf) {
        if (size < 2 || !c_utf8_continuation (data[1])) {
            return -1;
        }
        *codePoint = ((uint32_t)(first & 0x1f) << 6) | (uint32_t)(data[1] & 0x3f);
        *width = 2;
        return 0;
    }
    if (first >= 0xe0 && first <= 0xef) {
        if (size < 3) {
            return -1;
        }
        second = data[1];
        if ((first == 0xe0 && second < 0xa0) || (first == 0xed && second > 0x9f) || !c_utf8_continuation (second) ||
            !c_utf8_continuation (data[2])) {
            return -1;
        }
        *codePoint = ((uint32_t)(first & 0x0f) << 12) | ((uint32_t)(second & 0x3f) << 6) | (uint32_t)(data[2] & 0x3f);
        *width = 3;
        return 0;
    }
    if (first >= 0xf0 && first <= 0xf4) {
        if (size < 4) {
            return -1;
        }
        second = data[1];
        if ((first == 0xf0 && second < 0x90) || (first == 0xf4 && second > 0x8f) || !c_utf8_continuation (second) ||
            !c_utf8_continuation (data[2]) || !c_utf8_continuation (data[3])) {
            return -1;
        }
        *codePoint = ((uint32_t)(first & 0x07) << 18) | ((uint32_t)(second & 0x3f) << 12) |
                     ((uint32_t)(data[2] & 0x3f) << 6) | (uint32_t)(data[3] & 0x3f);
        *width = 4;
        return 0;
    }
    return -1;
}

bool c_utf8_validate (CStringView text)
{
    size_t errorOffset;

    return c_utf8_validate_with_error (text, &errorOffset) == 0;
}

int c_utf8_validate_with_error (CStringView text, size_t* errorOffset)
{
    size_t   offset = 0;
    size_t   width;
    uint32_t codePoint;

    if ((text.data == NULL && text.size != 0) || errorOffset == NULL) {
        if (errorOffset != NULL) {
            *errorOffset = 0;
        }
        errno = EINVAL;
        return -1;
    }
    while (offset < text.size) {
        if (c_utf8_decode_at ((const unsigned char*)text.data + offset, text.size - offset, &codePoint, &width) != 0) {
            *errorOffset = offset;
            errno = EILSEQ;
            return -1;
        }
        offset += width;
    }
    *errorOffset = text.size;
    return 0;
}

int c_utf8_decode (CStringView text, uint32_t* codePoint, size_t* width)
{
    if ((text.data == NULL && text.size != 0) || text.size == 0 || codePoint == NULL || width == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_decode_at ((const unsigned char*)text.data, text.size, codePoint, width) != 0) {
        errno = EILSEQ;
        return -1;
    }
    return 0;
}

int c_utf8_encode (uint32_t codePoint, char* buffer, size_t capacity, size_t* width)
{
    size_t required;

    if (buffer == NULL || width == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (codePoint <= 0x7f) {
        required = 1;
    } else if (codePoint <= 0x7ff) {
        required = 2;
    } else if (!c_unicode_is_scalar (codePoint)) {
        required = 0;
    } else {
        required = codePoint <= 0xffff ? 3 : 4;
    }
    if (required == 0) {
        errno = EINVAL;
        return -1;
    }
    if (capacity < required) {
        errno = ERANGE;
        return -1;
    }
    if (required == 1) {
        buffer[0] = (char)codePoint;
    } else if (required == 2) {
        buffer[0] = (char)(0xc0 | (codePoint >> 6));
        buffer[1] = (char)(0x80 | (codePoint & 0x3f));
    } else if (required == 3) {
        buffer[0] = (char)(0xe0 | (codePoint >> 12));
        buffer[1] = (char)(0x80 | ((codePoint >> 6) & 0x3f));
        buffer[2] = (char)(0x80 | (codePoint & 0x3f));
    } else {
        buffer[0] = (char)(0xf0 | (codePoint >> 18));
        buffer[1] = (char)(0x80 | ((codePoint >> 12) & 0x3f));
        buffer[2] = (char)(0x80 | ((codePoint >> 6) & 0x3f));
        buffer[3] = (char)(0x80 | (codePoint & 0x3f));
    }
    *width = required;
    return 0;
}

int c_utf8_count (CStringView text, size_t* count)
{
    size_t   offset = 0;
    size_t   width;
    size_t   result = 0;
    uint32_t codePoint;

    if ((text.data == NULL && text.size != 0) || count == NULL) {
        errno = EINVAL;
        return -1;
    }
    while (offset < text.size) {
        if (c_utf8_decode_at ((const unsigned char*)text.data + offset, text.size - offset, &codePoint, &width) != 0) {
            errno = EILSEQ;
            return -1;
        }
        offset += width;
        ++result;
    }
    *count = result;
    return 0;
}

int c_utf8_next (CStringView text, size_t offset, size_t* nextOffset, uint32_t* codePoint)
{
    size_t   width;
    size_t   result;
    uint32_t value;

    if ((text.data == NULL && text.size != 0) || nextOffset == NULL || codePoint == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset >= text.size) {
        errno = ERANGE;
        return -1;
    }
    if (c_utf8_decode_at ((const unsigned char*)text.data + offset, text.size - offset, &value, &width) != 0) {
        errno = EILSEQ;
        return -1;
    }
    result = offset + width;
    *nextOffset = result;
    *codePoint = value;
    return 0;
}

int c_utf8_previous (CStringView text, size_t offset, size_t* previousOffset, uint32_t* codePoint)
{
    size_t   candidate;
    size_t   width;
    uint32_t value;

    if ((text.data == NULL && text.size != 0) || previousOffset == NULL || codePoint == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset == 0 || offset > text.size) {
        errno = ERANGE;
        return -1;
    }
    candidate = offset - 1;
    while (candidate > 0 && c_utf8_continuation ((unsigned char)text.data[candidate]) && offset - candidate < 4) {
        --candidate;
    }
    if (c_utf8_decode_at ((const unsigned char*)text.data + candidate, offset - candidate, &value, &width) != 0 ||
        candidate + width != offset) {
        errno = EILSEQ;
        return -1;
    }
    *previousOffset = candidate;
    *codePoint = value;
    return 0;
}

static bool c_unicode_grapheme_break_control (CUnicodeGraphemeBreakClass value)
{
    return value == C_UNICODE_GRAPHEME_BREAK_CR || value == C_UNICODE_GRAPHEME_BREAK_LF ||
           value == C_UNICODE_GRAPHEME_BREAK_CONTROL;
}

typedef enum
{
    C_UNICODE_INDIC_CONJUNCT_STATE_NONE,
    C_UNICODE_INDIC_CONJUNCT_STATE_CONSONANT,
    C_UNICODE_INDIC_CONJUNCT_STATE_LINKER
} CUnicodeIndicConjunctState;

int c_utf8_grapheme_next (CStringView text, size_t offset, size_t* nextOffset)
{
    CUnicodeGraphemeBreakClass previousClass;
    CUnicodeGraphemeBreakClass currentClass;
    size_t                     currentOffset;
    size_t                     followingOffset;
    uint32_t                   previousCodePoint;
    uint32_t                   currentCodePoint;
    size_t                     regionalIndicatorCount = 0;
    bool                       extendedPictographicSuffix;
    bool                       extendedPictographicZwj = false;
    bool                       shouldBreak;
    CUnicodeIndicConjunctState indicConjunctState = C_UNICODE_INDIC_CONJUNCT_STATE_NONE;

    if ((text.data == NULL && text.size != 0) || nextOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset >= text.size) {
        errno = ERANGE;
        return -1;
    }
    if (c_utf8_next (text, offset, &currentOffset, &previousCodePoint) != 0) {
        return -1;
    }
    previousClass = c_unicode_grapheme_break_class (previousCodePoint);
    regionalIndicatorCount = previousClass == C_UNICODE_GRAPHEME_BREAK_REGIONAL_INDICATOR ? 1 : 0;
    extendedPictographicSuffix = c_unicode_is_extended_pictographic (previousCodePoint);
    indicConjunctState =
        c_unicode_indic_conjunct_break_class (previousCodePoint) == C_UNICODE_INDIC_CONJUNCT_BREAK_CONSONANT
            ? C_UNICODE_INDIC_CONJUNCT_STATE_CONSONANT
            : C_UNICODE_INDIC_CONJUNCT_STATE_NONE;

    while (currentOffset < text.size) {
        if (c_utf8_next (text, currentOffset, &followingOffset, &currentCodePoint) != 0) {
            return -1;
        }
        currentClass = c_unicode_grapheme_break_class (currentCodePoint);
        shouldBreak = true;

        if (previousClass == C_UNICODE_GRAPHEME_BREAK_CR && currentClass == C_UNICODE_GRAPHEME_BREAK_LF) {
            shouldBreak = false;
        } else if (c_unicode_grapheme_break_control (previousClass) ||
                   c_unicode_grapheme_break_control (currentClass)) {
            shouldBreak = true;
        } else if (previousClass == C_UNICODE_GRAPHEME_BREAK_L &&
                   (currentClass == C_UNICODE_GRAPHEME_BREAK_L || currentClass == C_UNICODE_GRAPHEME_BREAK_V ||
                    currentClass == C_UNICODE_GRAPHEME_BREAK_LV || currentClass == C_UNICODE_GRAPHEME_BREAK_LVT)) {
            shouldBreak = false;
        } else if ((previousClass == C_UNICODE_GRAPHEME_BREAK_LV || previousClass == C_UNICODE_GRAPHEME_BREAK_V) &&
                   (currentClass == C_UNICODE_GRAPHEME_BREAK_V || currentClass == C_UNICODE_GRAPHEME_BREAK_T)) {
            shouldBreak = false;
        } else if ((previousClass == C_UNICODE_GRAPHEME_BREAK_LVT || previousClass == C_UNICODE_GRAPHEME_BREAK_T) &&
                   currentClass == C_UNICODE_GRAPHEME_BREAK_T) {
            shouldBreak = false;
        } else if (currentClass == C_UNICODE_GRAPHEME_BREAK_EXTEND || currentClass == C_UNICODE_GRAPHEME_BREAK_ZWJ ||
                   currentClass == C_UNICODE_GRAPHEME_BREAK_SPACING_MARK ||
                   previousClass == C_UNICODE_GRAPHEME_BREAK_PREPEND) {
            shouldBreak = false;
        } else if (c_unicode_indic_conjunct_break_class (currentCodePoint) ==
                       C_UNICODE_INDIC_CONJUNCT_BREAK_CONSONANT &&
                   indicConjunctState == C_UNICODE_INDIC_CONJUNCT_STATE_LINKER) {
            shouldBreak = false;
        } else if (extendedPictographicZwj && c_unicode_is_extended_pictographic (currentCodePoint)) {
            shouldBreak = false;
        } else if (previousClass == C_UNICODE_GRAPHEME_BREAK_REGIONAL_INDICATOR &&
                   currentClass == C_UNICODE_GRAPHEME_BREAK_REGIONAL_INDICATOR && (regionalIndicatorCount % 2) == 1) {
            shouldBreak = false;
        }

        if (shouldBreak) {
            *nextOffset = currentOffset;
            return 0;
        }

        if (currentClass == C_UNICODE_GRAPHEME_BREAK_REGIONAL_INDICATOR) {
            ++regionalIndicatorCount;
        } else {
            regionalIndicatorCount = 0;
        }
        if (currentClass == C_UNICODE_GRAPHEME_BREAK_ZWJ) {
            extendedPictographicZwj = extendedPictographicSuffix;
            extendedPictographicSuffix = false;
        } else if (currentClass == C_UNICODE_GRAPHEME_BREAK_EXTEND) {
            extendedPictographicZwj = false;
        } else {
            extendedPictographicZwj = false;
            extendedPictographicSuffix = c_unicode_is_extended_pictographic (currentCodePoint);
        }
        previousClass = currentClass;
        switch (c_unicode_indic_conjunct_break_class (currentCodePoint)) {
        case C_UNICODE_INDIC_CONJUNCT_BREAK_CONSONANT:
            indicConjunctState = C_UNICODE_INDIC_CONJUNCT_STATE_CONSONANT;
            break;
        case C_UNICODE_INDIC_CONJUNCT_BREAK_EXTEND:
            break;
        case C_UNICODE_INDIC_CONJUNCT_BREAK_LINKER:
            indicConjunctState = indicConjunctState == C_UNICODE_INDIC_CONJUNCT_STATE_CONSONANT ||
                                         indicConjunctState == C_UNICODE_INDIC_CONJUNCT_STATE_LINKER
                                     ? C_UNICODE_INDIC_CONJUNCT_STATE_LINKER
                                     : C_UNICODE_INDIC_CONJUNCT_STATE_NONE;
            break;
        default:
            indicConjunctState = C_UNICODE_INDIC_CONJUNCT_STATE_NONE;
            break;
        }
        currentOffset = followingOffset;
    }

    *nextOffset = text.size;
    return 0;
}

static bool c_unicode_word_break_ignored (CUnicodeWordBreakClass value)
{
    return value == C_UNICODE_WORD_BREAK_EXTEND || value == C_UNICODE_WORD_BREAK_FORMAT ||
           value == C_UNICODE_WORD_BREAK_ZWJ;
}

static bool c_unicode_word_break_newline (CUnicodeWordBreakClass value)
{
    return value == C_UNICODE_WORD_BREAK_CR || value == C_UNICODE_WORD_BREAK_LF ||
           value == C_UNICODE_WORD_BREAK_NEWLINE;
}

static bool c_unicode_word_break_ah_letter (CUnicodeWordBreakClass value)
{
    return value == C_UNICODE_WORD_BREAK_ALETTER || value == C_UNICODE_WORD_BREAK_HEBREW_LETTER;
}

static bool c_unicode_word_break_mid_num_let_q (CUnicodeWordBreakClass value)
{
    return value == C_UNICODE_WORD_BREAK_MIDNUMLET || value == C_UNICODE_WORD_BREAK_SINGLE_QUOTE;
}

static int c_utf8_word_peek_significant (CStringView text, size_t offset, CUnicodeWordBreakClass* value,
                                         uint32_t* codePoint)
{
    size_t nextOffset;

    while (offset < text.size) {
        if (c_utf8_next (text, offset, &nextOffset, codePoint) != 0) {
            return -1;
        }
        *value = c_unicode_word_break_class (*codePoint);
        if (!c_unicode_word_break_ignored (*value)) {
            return 0;
        }
        offset = nextOffset;
    }
    return 1;
}

int c_utf8_word_next (CStringView text, size_t offset, size_t* nextOffset)
{
    CUnicodeWordBreakClass previousClass = C_UNICODE_WORD_BREAK_OTHER;
    CUnicodeWordBreakClass previousSignificant = C_UNICODE_WORD_BREAK_OTHER;
    CUnicodeWordBreakClass beforePreviousSignificant = C_UNICODE_WORD_BREAK_OTHER;
    CUnicodeWordBreakClass currentClass;
    CUnicodeWordBreakClass followingClass;
    size_t                 currentOffset;
    size_t                 followingOffset;
    uint32_t               previousCodePoint;
    uint32_t               currentCodePoint;
    uint32_t               followingCodePoint;
    size_t                 regionalIndicatorCount = 0;
    bool                   hasPreviousSignificant = false;
    bool                   hasBeforePreviousSignificant = false;
    bool                   previousWasZwj = false;
    bool                   shouldBreak;
    bool                   currentIgnored;
    int                    peekResult;

    if ((text.data == NULL && text.size != 0) || nextOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset >= text.size) {
        errno = ERANGE;
        return -1;
    }
    if (c_utf8_next (text, offset, &currentOffset, &previousCodePoint) != 0) {
        return -1;
    }
    previousClass = c_unicode_word_break_class (previousCodePoint);
    if (!c_unicode_word_break_ignored (previousClass)) {
        previousSignificant = previousClass;
        hasPreviousSignificant = true;
        regionalIndicatorCount = previousClass == C_UNICODE_WORD_BREAK_REGIONAL_INDICATOR ? 1 : 0;
    } else if (previousClass == C_UNICODE_WORD_BREAK_ZWJ) {
        previousWasZwj = true;
    }

    while (currentOffset < text.size) {
        if (c_utf8_next (text, currentOffset, &followingOffset, &currentCodePoint) != 0) {
            return -1;
        }
        currentClass = c_unicode_word_break_class (currentCodePoint);
        currentIgnored = c_unicode_word_break_ignored (currentClass);
        shouldBreak = true;

        if (previousClass == C_UNICODE_WORD_BREAK_CR && currentClass == C_UNICODE_WORD_BREAK_LF) {
            shouldBreak = false;
        } else if (c_unicode_word_break_newline (previousClass) || c_unicode_word_break_newline (currentClass)) {
            shouldBreak = true;
        } else if (previousWasZwj && c_unicode_is_extended_pictographic (currentCodePoint)) {
            shouldBreak = false;
        } else if (previousClass == C_UNICODE_WORD_BREAK_WSEGSPACE && currentClass == C_UNICODE_WORD_BREAK_WSEGSPACE) {
            shouldBreak = false;
        } else if (currentIgnored) {
            shouldBreak = false;
        } else if (hasPreviousSignificant) {
            peekResult = c_utf8_word_peek_significant (text, followingOffset, &followingClass, &followingCodePoint);
            if (peekResult < 0) {
                return -1;
            }
            if (c_unicode_word_break_ah_letter (previousSignificant) && c_unicode_word_break_ah_letter (currentClass)) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_WORD_BREAK_KATAKANA &&
                       currentClass == C_UNICODE_WORD_BREAK_KATAKANA) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_WORD_BREAK_NUMERIC &&
                       currentClass == C_UNICODE_WORD_BREAK_NUMERIC) {
                shouldBreak = false;
            } else if (c_unicode_word_break_ah_letter (previousSignificant) &&
                       currentClass == C_UNICODE_WORD_BREAK_NUMERIC) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_WORD_BREAK_NUMERIC &&
                       c_unicode_word_break_ah_letter (currentClass)) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_WORD_BREAK_HEBREW_LETTER &&
                       currentClass == C_UNICODE_WORD_BREAK_SINGLE_QUOTE) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_WORD_BREAK_EXTENDNUMLET &&
                       (c_unicode_word_break_ah_letter (currentClass) || currentClass == C_UNICODE_WORD_BREAK_NUMERIC ||
                        currentClass == C_UNICODE_WORD_BREAK_KATAKANA)) {
                shouldBreak = false;
            } else if ((c_unicode_word_break_ah_letter (previousSignificant) ||
                        previousSignificant == C_UNICODE_WORD_BREAK_NUMERIC ||
                        previousSignificant == C_UNICODE_WORD_BREAK_KATAKANA ||
                        previousSignificant == C_UNICODE_WORD_BREAK_EXTENDNUMLET) &&
                       currentClass == C_UNICODE_WORD_BREAK_EXTENDNUMLET) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_WORD_BREAK_REGIONAL_INDICATOR &&
                       currentClass == C_UNICODE_WORD_BREAK_REGIONAL_INDICATOR && (regionalIndicatorCount % 2) == 1) {
                shouldBreak = false;
            } else if (c_unicode_word_break_ah_letter (previousSignificant) &&
                       (currentClass == C_UNICODE_WORD_BREAK_MIDLETTER ||
                        c_unicode_word_break_mid_num_let_q (currentClass)) &&
                       peekResult == 0 && c_unicode_word_break_ah_letter (followingClass)) {
                shouldBreak = false;
            } else if (hasBeforePreviousSignificant && c_unicode_word_break_ah_letter (beforePreviousSignificant) &&
                       (previousSignificant == C_UNICODE_WORD_BREAK_MIDLETTER ||
                        c_unicode_word_break_mid_num_let_q (previousSignificant)) &&
                       c_unicode_word_break_ah_letter (currentClass)) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_WORD_BREAK_HEBREW_LETTER &&
                       currentClass == C_UNICODE_WORD_BREAK_DOUBLE_QUOTE && peekResult == 0 &&
                       followingClass == C_UNICODE_WORD_BREAK_HEBREW_LETTER) {
                shouldBreak = false;
            } else if (hasBeforePreviousSignificant &&
                       beforePreviousSignificant == C_UNICODE_WORD_BREAK_HEBREW_LETTER &&
                       previousSignificant == C_UNICODE_WORD_BREAK_DOUBLE_QUOTE &&
                       currentClass == C_UNICODE_WORD_BREAK_HEBREW_LETTER) {
                shouldBreak = false;
            } else if (hasBeforePreviousSignificant && beforePreviousSignificant == C_UNICODE_WORD_BREAK_NUMERIC &&
                       (previousSignificant == C_UNICODE_WORD_BREAK_MIDNUM ||
                        c_unicode_word_break_mid_num_let_q (previousSignificant)) &&
                       currentClass == C_UNICODE_WORD_BREAK_NUMERIC) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_WORD_BREAK_NUMERIC &&
                       (currentClass == C_UNICODE_WORD_BREAK_MIDNUM ||
                        c_unicode_word_break_mid_num_let_q (currentClass)) &&
                       peekResult == 0 && followingClass == C_UNICODE_WORD_BREAK_NUMERIC) {
                shouldBreak = false;
            }
        }

        if (shouldBreak) {
            *nextOffset = currentOffset;
            return 0;
        }

        if (currentIgnored) {
            previousWasZwj = currentClass == C_UNICODE_WORD_BREAK_ZWJ;
        } else {
            beforePreviousSignificant = previousSignificant;
            hasBeforePreviousSignificant = hasPreviousSignificant;
            previousSignificant = currentClass;
            hasPreviousSignificant = true;
            previousWasZwj = false;
            if (currentClass == C_UNICODE_WORD_BREAK_REGIONAL_INDICATOR) {
                ++regionalIndicatorCount;
            } else {
                regionalIndicatorCount = 0;
            }
        }
        previousClass = currentClass;
        currentOffset = followingOffset;
    }

    *nextOffset = text.size;
    return 0;
}

static bool c_unicode_sentence_break_ignored (CUnicodeSentenceBreakClass value)
{
    return value == C_UNICODE_SENTENCE_BREAK_EXTEND || value == C_UNICODE_SENTENCE_BREAK_FORMAT;
}

static bool c_unicode_sentence_break_para_sep (CUnicodeSentenceBreakClass value)
{
    return value == C_UNICODE_SENTENCE_BREAK_CR || value == C_UNICODE_SENTENCE_BREAK_LF ||
           value == C_UNICODE_SENTENCE_BREAK_SEP;
}

static bool c_unicode_sentence_break_term (CUnicodeSentenceBreakClass value)
{
    return value == C_UNICODE_SENTENCE_BREAK_ATERM || value == C_UNICODE_SENTENCE_BREAK_STERM;
}

int c_utf8_sentence_next (CStringView text, size_t offset, size_t* nextOffset)
{
    CUnicodeSentenceBreakClass previousClass = C_UNICODE_SENTENCE_BREAK_OTHER;
    CUnicodeSentenceBreakClass previousSignificant = C_UNICODE_SENTENCE_BREAK_OTHER;
    CUnicodeSentenceBreakClass beforePreviousSignificant = C_UNICODE_SENTENCE_BREAK_OTHER;
    CUnicodeSentenceBreakClass currentClass;
    size_t                     currentOffset;
    size_t                     followingOffset;
    uint32_t                   previousCodePoint;
    uint32_t                   currentCodePoint;
    bool                       hasPreviousSignificant = false;
    bool                       hasBeforePreviousSignificant = false;
    bool                       pendingTerm = false;
    bool                       afterATermCandidate = false;
    size_t                     pendingBoundaryOffset = (size_t)-1;
    bool                       shouldBreak;

    if ((text.data == NULL && text.size != 0) || nextOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset >= text.size) {
        errno = ERANGE;
        return -1;
    }
    if (c_utf8_next (text, offset, &currentOffset, &previousCodePoint) != 0) {
        return -1;
    }
    previousClass = c_unicode_sentence_break_class (previousCodePoint);
    if (!c_unicode_sentence_break_ignored (previousClass)) {
        previousSignificant = previousClass;
        hasPreviousSignificant = true;
        pendingTerm = c_unicode_sentence_break_term (previousClass);
        afterATermCandidate = previousClass == C_UNICODE_SENTENCE_BREAK_ATERM;
    }

    while (currentOffset < text.size) {
        if (c_utf8_next (text, currentOffset, &followingOffset, &currentCodePoint) != 0) {
            return -1;
        }
        currentClass = c_unicode_sentence_break_class (currentCodePoint);

        if (pendingBoundaryOffset != (size_t)-1 && !c_unicode_sentence_break_ignored (currentClass)) {
            if (currentClass == C_UNICODE_SENTENCE_BREAK_LOWER) {
                pendingBoundaryOffset = (size_t)-1;
            } else if (currentClass != C_UNICODE_SENTENCE_BREAK_CLOSE && currentClass != C_UNICODE_SENTENCE_BREAK_SP &&
                       currentClass != C_UNICODE_SENTENCE_BREAK_SCONTINUE &&
                       !c_unicode_sentence_break_term (currentClass)) {
                *nextOffset = pendingBoundaryOffset;
                return 0;
            }
        }
        shouldBreak = true;

        if (previousClass == C_UNICODE_SENTENCE_BREAK_CR && currentClass == C_UNICODE_SENTENCE_BREAK_LF) {
            shouldBreak = false;
        } else if (c_unicode_sentence_break_para_sep (previousClass)) {
            shouldBreak = true;
        } else if (c_unicode_sentence_break_para_sep (currentClass)) {
            shouldBreak = false;
        } else if (c_unicode_sentence_break_ignored (currentClass)) {
            shouldBreak = previousSignificant == C_UNICODE_SENTENCE_BREAK_CR ||
                          previousSignificant == C_UNICODE_SENTENCE_BREAK_LF ||
                          previousSignificant == C_UNICODE_SENTENCE_BREAK_SEP;
        } else if (pendingTerm) {
            if (previousSignificant == C_UNICODE_SENTENCE_BREAK_ATERM &&
                currentClass == C_UNICODE_SENTENCE_BREAK_NUMERIC) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_SENTENCE_BREAK_ATERM &&
                       (currentClass == C_UNICODE_SENTENCE_BREAK_UPPER) && hasBeforePreviousSignificant &&
                       (beforePreviousSignificant == C_UNICODE_SENTENCE_BREAK_UPPER ||
                        beforePreviousSignificant == C_UNICODE_SENTENCE_BREAK_LOWER)) {
                shouldBreak = false;
            } else if (afterATermCandidate && currentClass == C_UNICODE_SENTENCE_BREAK_LOWER) {
                shouldBreak = false;
            } else if (c_unicode_sentence_break_term (previousSignificant) &&
                       (currentClass == C_UNICODE_SENTENCE_BREAK_SCONTINUE ||
                        c_unicode_sentence_break_term (currentClass))) {
                shouldBreak = false;
            } else if (previousSignificant == C_UNICODE_SENTENCE_BREAK_CLOSE) {
                shouldBreak =
                    currentClass != C_UNICODE_SENTENCE_BREAK_CLOSE && currentClass != C_UNICODE_SENTENCE_BREAK_SP &&
                    currentClass != C_UNICODE_SENTENCE_BREAK_SCONTINUE && !c_unicode_sentence_break_term (currentClass);
            } else if (previousSignificant == C_UNICODE_SENTENCE_BREAK_SP) {
                if (currentClass == C_UNICODE_SENTENCE_BREAK_CLOSE) {
                    pendingBoundaryOffset = currentOffset;
                    shouldBreak = false;
                } else {
                    shouldBreak = currentClass != C_UNICODE_SENTENCE_BREAK_SP &&
                                  currentClass != C_UNICODE_SENTENCE_BREAK_SCONTINUE &&
                                  !c_unicode_sentence_break_term (currentClass);
                }
            } else if (currentClass == C_UNICODE_SENTENCE_BREAK_CLOSE || currentClass == C_UNICODE_SENTENCE_BREAK_SP ||
                       currentClass == C_UNICODE_SENTENCE_BREAK_SCONTINUE) {
                shouldBreak = currentClass == C_UNICODE_SENTENCE_BREAK_SCONTINUE &&
                              previousSignificant != C_UNICODE_SENTENCE_BREAK_STERM;
            } else {
                shouldBreak = true;
            }
        } else {
            shouldBreak = false;
        }

        if (shouldBreak) {
            *nextOffset = currentOffset;
            return 0;
        }

        if (!c_unicode_sentence_break_ignored (currentClass)) {
            beforePreviousSignificant = previousSignificant;
            hasBeforePreviousSignificant = hasPreviousSignificant;
            previousSignificant = currentClass;
            hasPreviousSignificant = true;
            if (c_unicode_sentence_break_term (currentClass)) {
                pendingTerm = true;
                afterATermCandidate = currentClass == C_UNICODE_SENTENCE_BREAK_ATERM;
            } else if (currentClass == C_UNICODE_SENTENCE_BREAK_CLOSE || currentClass == C_UNICODE_SENTENCE_BREAK_SP) {
                /* Keep the pending sentence terminator through Close/Sp. */
            } else if (currentClass == C_UNICODE_SENTENCE_BREAK_SCONTINUE) {
                pendingTerm = false;
                afterATermCandidate = false;
            } else if (pendingTerm && afterATermCandidate && currentClass != C_UNICODE_SENTENCE_BREAK_LOWER &&
                       currentClass != C_UNICODE_SENTENCE_BREAK_UPPER &&
                       currentClass != C_UNICODE_SENTENCE_BREAK_OLETTER) {
                /* Keep the SB8 candidate through neutral characters. */
            } else {
                pendingTerm = false;
                afterATermCandidate = false;
            }
        }
        previousClass = currentClass;
        currentOffset = followingOffset;
    }

    *nextOffset = text.size;
    return 0;
}

int c_utf8_casefold (CStringView text, char* buffer, size_t capacity, size_t* required)
{
    size_t   offset = 0;
    size_t   outputSize = 0;
    size_t   outputOffset = 0;
    char     encoded[4];
    uint32_t codePoint;
    size_t   width;
    size_t   nextOffset;
    if (required == NULL || (text.data == NULL && text.size != 0) || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    while (offset < text.size) {
        if (c_utf8_next (text, offset, &nextOffset, &codePoint) != 0)
            return -1;
        codePoint = c_unicode_to_lowercase (codePoint);
        if (c_utf8_encode (codePoint, encoded, sizeof (encoded), &width) != 0)
            return -1;
        if (outputSize > SIZE_MAX - width) {
            errno = EOVERFLOW;
            return -1;
        }
        outputSize += width;
        offset = nextOffset;
    }
    *required = outputSize;
    if (capacity < outputSize) {
        errno = ERANGE;
        return -1;
    }
    offset = 0;
    while (offset < text.size) {
        if (c_utf8_next (text, offset, &nextOffset, &codePoint) != 0)
            return -1;
        codePoint = c_unicode_to_lowercase (codePoint);
        if (c_utf8_encode (codePoint, buffer + outputOffset, capacity - outputOffset, &width) != 0)
            return -1;
        outputOffset += width;
        offset = nextOffset;
    }
    return 0;
}

int c_utf8_substring (CStringView text, size_t start, size_t length, char* buffer, size_t capacity, size_t* required)
{
    size_t offset = 0;
    size_t begin;
    size_t end;
    size_t index;
    if (required == NULL || (text.data == NULL && text.size != 0) || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < start; ++index) {
        if (c_utf8_next (text, offset, &offset, &(uint32_t){0}) != 0) {
            errno = ERANGE;
            return -1;
        }
    }
    begin = offset;
    for (index = 0; index < length; ++index) {
        if (c_utf8_next (text, offset, &offset, &(uint32_t){0}) != 0) {
            errno = ERANGE;
            return -1;
        }
    }
    end = offset;
    *required = end - begin;
    if (capacity < *required) {
        errno = ERANGE;
        return -1;
    }
    if (*required != 0)
        memcpy (buffer, text.data + begin, *required);
    return 0;
}

int c_utf8_to_ucs4 (CStringView text, uint32_t* buffer, size_t capacity, size_t* required)
{
    size_t   offset = 0;
    size_t   count = 0;
    uint32_t codePoint;
    if (required == NULL || (text.data == NULL && text.size != 0) || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    while (offset < text.size) {
        if (c_utf8_next (text, offset, &offset, &codePoint) != 0)
            return -1;
        if (count == SIZE_MAX) {
            errno = EOVERFLOW;
            return -1;
        }
        ++count;
    }
    *required = count;
    if (capacity < count) {
        errno = ERANGE;
        return -1;
    }
    if (count != 0 && buffer == NULL) {
        errno = EINVAL;
        return -1;
    }
    offset = 0;
    count = 0;
    while (offset < text.size) {
        if (c_utf8_next (text, offset, &offset, &codePoint) != 0)
            return -1;
        buffer[count++] = codePoint;
    }
    return 0;
}

int c_ucs4_to_utf8 (const uint32_t* codePoints, size_t count, char* buffer, size_t capacity, size_t* required)
{
    size_t index;
    size_t outputSize = 0;
    size_t outputOffset = 0;
    size_t width;
    char   encoded[4];
    if (required == NULL || (codePoints == NULL && count != 0) || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < count; ++index) {
        if (c_utf8_encode (codePoints[index], encoded, sizeof (encoded), &width) != 0)
            return -1;
        if (outputSize > SIZE_MAX - width) {
            errno = EOVERFLOW;
            return -1;
        }
        outputSize += width;
    }
    *required = outputSize;
    if (capacity < outputSize) {
        errno = ERANGE;
        return -1;
    }
    if (outputSize != 0 && buffer == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < count; ++index) {
        if (c_utf8_encode (codePoints[index], buffer + outputOffset, capacity - outputOffset, &width) != 0)
            return -1;
        outputOffset += width;
    }
    return 0;
}

int c_utf8_to_utf16 (CStringView text, uint16_t* buffer, size_t capacity, size_t* required)
{
    size_t   offset = 0;
    size_t   needed = 0;
    uint32_t codePoint;
    size_t   width;

    if (required == NULL || (buffer == NULL && capacity != 0) || (text.data == NULL && text.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    while (offset < text.size) {
        if (c_utf8_decode ((CStringView){text.data + offset, text.size - offset}, &codePoint, &width) != 0)
            return -1;
        if (codePoint > 0xffffu) {
            if (needed > SIZE_MAX - 2) {
                errno = ERANGE;
                return -1;
            }
            needed += 2;
        } else {
            ++needed;
        }
        offset += width;
    }
    *required = needed;
    if (capacity < needed) {
        errno = ERANGE;
        return -1;
    }
    offset = 0;
    needed = 0;
    while (offset < text.size) {
        (void)c_utf8_decode ((CStringView){text.data + offset, text.size - offset}, &codePoint, &width);
        if (codePoint > 0xffffu) {
            codePoint -= 0x10000u;
            buffer[needed++] = (uint16_t)(0xd800u + (codePoint >> 10));
            buffer[needed++] = (uint16_t)(0xdc00u + (codePoint & 0x3ffu));
        } else {
            buffer[needed++] = (uint16_t)codePoint;
        }
        offset += width;
    }
    return 0;
}

int c_utf16_to_utf8 (const uint16_t* codeUnits, size_t count, char* buffer, size_t capacity, size_t* required)
{
    size_t   index;
    size_t   needed = 0;
    uint32_t codePoint;
    char     encoded[4];
    size_t   width;

    if (required == NULL || (codeUnits == NULL && count != 0) || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < count; ++index) {
        codePoint = codeUnits[index];
        if (codePoint >= 0xd800u && codePoint <= 0xdbffu) {
            if (index + 1 >= count || codeUnits[index + 1] < 0xdc00u || codeUnits[index + 1] > 0xdfffu) {
                errno = EILSEQ;
                return -1;
            }
            codePoint = 0x10000u + ((codePoint - 0xd800u) << 10) + (codeUnits[++index] - 0xdc00u);
        } else if (codePoint >= 0xdc00u && codePoint <= 0xdfffu) {
            errno = EILSEQ;
            return -1;
        }
        if (c_utf8_encode (codePoint, encoded, sizeof (encoded), &width) != 0)
            return -1;
        if (needed > SIZE_MAX - width) {
            errno = ERANGE;
            return -1;
        }
        needed += width;
    }
    *required = needed;
    if (capacity < needed) {
        errno = ERANGE;
        return -1;
    }
    index = 0;
    needed = 0;
    while (index < count) {
        codePoint = codeUnits[index++];
        if (codePoint >= 0xd800u && codePoint <= 0xdbffu)
            codePoint = 0x10000u + ((codePoint - 0xd800u) << 10) + (codeUnits[index++] - 0xdc00u);
        (void)c_utf8_encode (codePoint, buffer + needed, capacity - needed, &width);
        needed += width;
    }
    return 0;
}
