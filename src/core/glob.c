#include "glob.h"

#include <errno.h>
#include <stdint.h>

static int c_glob_class (CStringView pattern, size_t offset, unsigned char value, size_t* nextOffset, bool* matched)
{
    bool          negate = false;
    bool          hasItem = false;
    unsigned char first;
    unsigned char last;

    *matched = false;
    ++offset;
    if (offset < pattern.size && (pattern.data[offset] == '!' || pattern.data[offset] == '^')) {
        negate = true;
        ++offset;
    }
    if (offset < pattern.size && pattern.data[offset] == ']') {
        hasItem = true;
        *matched = value == (unsigned char)']';
        ++offset;
    }
    while (offset < pattern.size && pattern.data[offset] != ']') {
        if (pattern.data[offset] == '\\') {
            ++offset;
            if (offset >= pattern.size) {
                errno = EILSEQ;
                return -1;
            }
            first = (unsigned char)pattern.data[offset++];
        } else {
            first = (unsigned char)pattern.data[offset++];
        }
        last = first;
        if (offset + 1 < pattern.size && pattern.data[offset] == '-' && pattern.data[offset + 1] != ']') {
            offset += 1;
            if (pattern.data[offset] == '\\') {
                ++offset;
                if (offset >= pattern.size) {
                    errno = EILSEQ;
                    return -1;
                }
            }
            last = (unsigned char)pattern.data[offset++];
            if (first > last) {
                errno = EILSEQ;
                return -1;
            }
        }
        hasItem = true;
        if (value >= first && value <= last) {
            *matched = true;
        }
    }
    if (offset >= pattern.size || !hasItem) {
        errno = EILSEQ;
        return -1;
    }
    *matched = negate ? !*matched : *matched;
    *nextOffset = offset + 1;
    return 0;
}

static int c_glob_validate (CStringView pattern)
{
    size_t offset = 0;
    size_t nextOffset;
    bool   matched;

    while (offset < pattern.size) {
        if (pattern.data[offset] == '\\') {
            if (++offset >= pattern.size) {
                errno = EILSEQ;
                return -1;
            }
            ++offset;
        } else if (pattern.data[offset] == '[') {
            if (c_glob_class (pattern, offset, 0, &nextOffset, &matched) != 0) {
                return -1;
            }
            offset = nextOffset;
        } else {
            ++offset;
        }
    }
    return 0;
}

int c_glob_match (CStringView pattern, CStringView text, bool* matched)
{
    size_t patternOffset = 0;
    size_t textOffset = 0;
    size_t starPattern = SIZE_MAX;
    size_t starText = SIZE_MAX;
    bool   itemMatched;

    if ((pattern.data == NULL && pattern.size != 0) || (text.data == NULL && text.size != 0) || matched == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_glob_validate (pattern) != 0) {
        return -1;
    }
    while (textOffset < text.size) {
        if (patternOffset < pattern.size && pattern.data[patternOffset] == '*') {
            while (patternOffset < pattern.size && pattern.data[patternOffset] == '*') {
                ++patternOffset;
            }
            starPattern = patternOffset;
            starText = textOffset;
            continue;
        }
        itemMatched = false;
        if (patternOffset < pattern.size && pattern.data[patternOffset] == '?') {
            itemMatched = true;
            ++patternOffset;
        } else if (patternOffset < pattern.size && pattern.data[patternOffset] == '[') {
            if (c_glob_class (pattern, patternOffset, (unsigned char)text.data[textOffset], &patternOffset,
                              &itemMatched) != 0) {
                return -1;
            }
        } else if (patternOffset < pattern.size && pattern.data[patternOffset] == '\\') {
            ++patternOffset;
            if (patternOffset >= pattern.size) {
                errno = EILSEQ;
                return -1;
            }
            itemMatched = (unsigned char)pattern.data[patternOffset++] == (unsigned char)text.data[textOffset];
        } else if (patternOffset < pattern.size) {
            itemMatched = (unsigned char)pattern.data[patternOffset++] == (unsigned char)text.data[textOffset];
        }
        if (itemMatched) {
            ++textOffset;
            continue;
        }
        if (starPattern != SIZE_MAX && starText < text.size) {
            patternOffset = starPattern;
            textOffset = ++starText;
            continue;
        }
        *matched = false;
        return 0;
    }
    while (patternOffset < pattern.size && pattern.data[patternOffset] == '*') {
        ++patternOffset;
    }
    if (patternOffset < pattern.size && pattern.data[patternOffset] == '\\') {
        errno = EILSEQ;
        return -1;
    }
    *matched = patternOffset == pattern.size;
    return 0;
}
