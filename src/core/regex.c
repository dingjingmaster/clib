#include "regex.h"

#include <clib/memory.h>
#include <clib/string-util.h>
#include <clib/string.h>
#include <clib/strv-builder.h>

#include "utf8.h"

#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

#define C_REGEX_MATCH_LIMIT 1000000U
#define C_REGEX_DEPTH_LIMIT 10000U
#define C_REGEX_HEAP_LIMIT 8192U

struct _CRegex
{
    pcre2_code* code;
    char*       pattern;
    size_t      patternSize;
    size_t      captureCount;
};

struct _CRegexMatchInfo
{
    char*          text;
    size_t         textSize;
    CRegexCapture* captures;
    size_t         count;
    pcre2_code*    code;
    size_t         nextOffset;
    bool           matched;
};

CRegex* c_regex_new (CStringView pattern, size_t* errorOffset)
{
    return c_regex_new_full (pattern, 0, errorOffset);
}

CRegex* c_regex_new_full (CStringView pattern, unsigned int flags, size_t* errorOffset)
{
    CRegex*     regex;
    pcre2_code* code;
    char*       patternCopy;
    uint32_t    captureCount;
    PCRE2_SIZE  pcreErrorOffset;
    int         pcreError;

    if ((pattern.data == NULL && pattern.size != 0) || errorOffset == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_utf8_validate_with_error (pattern, errorOffset) != 0) {
        return NULL;
    }
    if ((flags & ~(unsigned int)(C_REGEX_CASELESS | C_REGEX_MULTILINE | C_REGEX_DOTALL | C_REGEX_EXTENDED)) != 0) {
        errno = EINVAL;
        return NULL;
    }
    code = pcre2_compile ((PCRE2_SPTR)pattern.data, pattern.size,
                          PCRE2_UTF | PCRE2_UCP | ((flags & C_REGEX_CASELESS) != 0 ? PCRE2_CASELESS : 0) |
                              ((flags & C_REGEX_MULTILINE) != 0 ? PCRE2_MULTILINE : 0) |
                              ((flags & C_REGEX_DOTALL) != 0 ? PCRE2_DOTALL : 0) |
                              ((flags & C_REGEX_EXTENDED) != 0 ? PCRE2_EXTENDED : 0),
                          &pcreError, &pcreErrorOffset, NULL);
    if (code == NULL) {
        *errorOffset = (size_t)pcreErrorOffset;
        errno = pcreError == PCRE2_ERROR_NOMEMORY ? ENOMEM : EILSEQ;
        return NULL;
    }
    if (pcre2_pattern_info (code, PCRE2_INFO_CAPTURECOUNT, &captureCount) != 0) {
        pcre2_code_free (code);
        errno = EINVAL;
        return NULL;
    }
    if (pattern.size == SIZE_MAX) {
        pcre2_code_free (code);
        errno = ERANGE;
        return NULL;
    }
    patternCopy = c_malloc (pattern.size + 1);
    if (patternCopy == NULL) {
        pcre2_code_free (code);
        return NULL;
    }
    if (pattern.size != 0)
        memcpy (patternCopy, pattern.data, pattern.size);
    patternCopy[pattern.size] = '\0';
    regex = c_malloc (sizeof (*regex));
    if (regex == NULL) {
        c_free (patternCopy);
        pcre2_code_free (code);
        return NULL;
    }
    regex->code = code;
    regex->pattern = patternCopy;
    regex->patternSize = pattern.size;
    regex->captureCount = (size_t)captureCount;
    *errorOffset = pattern.size;
    return regex;
}

CStringView c_regex_get_pattern (const CRegex* regex)
{
    if (regex == NULL)
        return (CStringView){NULL, 0};
    return c_string_view_from_data (regex->pattern, regex->patternSize);
}

size_t c_regex_get_capture_count (const CRegex* regex)
{
    return regex == NULL ? 0 : regex->captureCount;
}

static int c_regex_get_string_number_from_code (pcre2_code* code, CStringView name, size_t* number)
{
    char* nameData;
    int   pcreNumber;

    if (code == NULL || (name.data == NULL && name.size != 0) || name.size == 0 || number == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (name.size == SIZE_MAX) {
        errno = ERANGE;
        return -1;
    }
    nameData = c_malloc (name.size + 1);
    if (nameData == NULL)
        return -1;
    memcpy (nameData, name.data, name.size);
    nameData[name.size] = '\0';
    pcreNumber = pcre2_substring_number_from_name (code, (PCRE2_SPTR)nameData);
    c_free (nameData);
    if (pcreNumber < 0) {
        errno = ENOENT;
        return -1;
    }
    *number = (size_t)pcreNumber;
    return 0;
}

int c_regex_get_string_number (const CRegex* regex, CStringView name, size_t* number)
{
    if (regex == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_regex_get_string_number_from_code (regex->code, name, number);
}

static char* c_regex_text_copy (CStringView text)
{
    char* copy;

    if (text.size == SIZE_MAX) {
        errno = ERANGE;
        return NULL;
    }
    copy = c_malloc (text.size + 1);
    if (copy == NULL)
        return NULL;
    if (text.size != 0)
        memcpy (copy, text.data, text.size);
    copy[text.size] = '\0';
    return copy;
}

static bool c_regex_char_needs_escape (unsigned char value)
{
    return value == '\\' || value == '^' || value == '$' || value == '.' || value == '|' || value == '?' ||
           value == '*' || value == '+' || value == '(' || value == ')' || value == '[' || value == ']' ||
           value == '{' || value == '}';
}

int c_regex_escape_string (CStringView text, char** result)
{
    CString* output;
    size_t   errorOffset;
    size_t   index;

    if ((text.data == NULL && text.size != 0) || result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &errorOffset) != 0)
        return -1;
    output = c_string_new_capacity (text.size);
    if (output == NULL)
        return -1;
    for (index = 0; index < text.size; ++index) {
        unsigned char value = (unsigned char)text.data[index];

        if (value == '\0') {
            if (c_string_append (output, "\\x{0}") != 0) {
                c_string_free (output);
                return -1;
            }
            continue;
        }
        if (c_regex_char_needs_escape (value) && c_string_append_char (output, '\\') != 0) {
            c_string_free (output);
            return -1;
        }
        if (c_string_append_char (output, (char)value) != 0) {
            c_string_free (output);
            return -1;
        }
    }
    return c_string_free_to_data (output, result, &index);
}

void c_regex_free (CRegex* regex)
{
    if (regex != NULL) {
        pcre2_code_free (regex->code);
        c_free (regex->pattern);
        c_free (regex);
    }
}

int c_regex_match (const CRegex* regex, CStringView text, bool* matched)
{
    return c_regex_match_from (regex, text, 0, matched);
}

int c_regex_match_from (const CRegex* regex, CStringView text, size_t startOffset, bool* matched)
{
    pcre2_match_data*    matchData;
    pcre2_match_context* matchContext;
    int                  result;
    size_t               errorOffset;
    size_t               nextOffset;
    uint32_t             codePoint;

    if (regex == NULL || (text.data == NULL && text.size != 0) || startOffset > text.size || matched == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &errorOffset) != 0) {
        return -1;
    }
    if (startOffset > 0 && startOffset < text.size && c_utf8_next (text, startOffset, &nextOffset, &codePoint) != 0)
        return -1;
    matchData = pcre2_match_data_create_from_pattern (regex->code, NULL);
    matchContext = pcre2_match_context_create (NULL);
    if (matchData == NULL || matchContext == NULL) {
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        errno = ENOMEM;
        return -1;
    }
    pcre2_set_match_limit (matchContext, C_REGEX_MATCH_LIMIT);
    pcre2_set_depth_limit (matchContext, C_REGEX_DEPTH_LIMIT);
    pcre2_set_heap_limit (matchContext, C_REGEX_HEAP_LIMIT);
    result = pcre2_match (regex->code, (PCRE2_SPTR)text.data, text.size, startOffset, 0, matchData, matchContext);
    pcre2_match_data_free (matchData);
    pcre2_match_context_free (matchContext);
    if (result >= 0) {
        *matched = true;
        return 0;
    }
    if (result == PCRE2_ERROR_NOMATCH) {
        *matched = false;
        return 0;
    }
    errno = result == PCRE2_ERROR_NOMEMORY ? ENOMEM : ERANGE;
    return -1;
}

int c_regex_match_captures (const CRegex* regex, CStringView text, CRegexCapture* captures, size_t capacity,
                            size_t* count)
{
    return c_regex_match_captures_from (regex, text, 0, captures, capacity, count);
}

int c_regex_match_captures_from (const CRegex* regex, CStringView text, size_t startOffset, CRegexCapture* captures,
                                 size_t capacity, size_t* count)
{
    pcre2_match_data*    matchData;
    pcre2_match_context* matchContext;
    PCRE2_SIZE*          ovector;
    PCRE2_SIZE           captureCount;
    int                  result;
    size_t               errorOffset;
    size_t               index;
    size_t               nextOffset;
    uint32_t             codePoint;

    if (regex == NULL || (text.data == NULL && text.size != 0) || startOffset > text.size || count == NULL ||
        (captures == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &errorOffset) != 0) {
        return -1;
    }
    if (startOffset > 0 && startOffset < text.size && c_utf8_next (text, startOffset, &nextOffset, &codePoint) != 0)
        return -1;
    matchData = pcre2_match_data_create_from_pattern (regex->code, NULL);
    matchContext = pcre2_match_context_create (NULL);
    if (matchData == NULL || matchContext == NULL) {
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        errno = ENOMEM;
        return -1;
    }
    pcre2_set_match_limit (matchContext, C_REGEX_MATCH_LIMIT);
    pcre2_set_depth_limit (matchContext, C_REGEX_DEPTH_LIMIT);
    pcre2_set_heap_limit (matchContext, C_REGEX_HEAP_LIMIT);
    result = pcre2_match (regex->code, (PCRE2_SPTR)text.data, text.size, startOffset, 0, matchData, matchContext);
    if (result == PCRE2_ERROR_NOMATCH) {
        *count = 0;
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        return 0;
    }
    if (result < 0) {
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        errno = result == PCRE2_ERROR_NOMEMORY ? ENOMEM : ERANGE;
        return -1;
    }
    captureCount = pcre2_get_ovector_count (matchData);
    *count = (size_t)captureCount;
    if (capacity < (size_t)captureCount) {
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        errno = ERANGE;
        return -1;
    }
    ovector = pcre2_get_ovector_pointer (matchData);
    for (index = 0; index < (size_t)captureCount; index++) {
        captures[index].start = ovector[index * 2] == PCRE2_UNSET ? SIZE_MAX : (size_t)ovector[index * 2];
        captures[index].end = ovector[index * 2 + 1] == PCRE2_UNSET ? SIZE_MAX : (size_t)ovector[index * 2 + 1];
    }
    pcre2_match_data_free (matchData);
    pcre2_match_context_free (matchContext);
    return 0;
}

CRegexMatchInfo* c_regex_match_info_new (const CRegex* regex, CStringView text)
{
    return c_regex_match_info_new_from (regex, text, 0);
}

CRegexMatchInfo* c_regex_match_info_new_from (const CRegex* regex, CStringView text, size_t startOffset)
{
    CRegexMatchInfo* info;
    size_t           count;

    if (regex == NULL || (text.data == NULL && text.size != 0) || startOffset > text.size) {
        errno = EINVAL;
        return NULL;
    }
    if (c_regex_match_captures_from (regex, text, startOffset, NULL, 0, &count) == 0) {
        info = c_malloc0 (sizeof (*info));
        if (info == NULL) {
            return NULL;
        }
        info->text = c_regex_text_copy (text);
        if (info->text == NULL) {
            c_regex_match_info_free (info);
            return NULL;
        }
        info->textSize = text.size;
        info->matched = false;
        return info;
    }
    if (errno != ERANGE) {
        return NULL;
    }
    info = c_malloc0 (sizeof (*info));
    if (info == NULL) {
        return NULL;
    }
    info->text = c_regex_text_copy (text);
    info->captures = c_malloc_array (count, sizeof (*info->captures));
    info->code = pcre2_code_copy (regex->code);
    if (info->text == NULL || info->captures == NULL || info->code == NULL) {
        c_regex_match_info_free (info);
        return NULL;
    }
    if (c_regex_match_captures_from (regex, c_string_view_from_data (info->text, text.size), startOffset,
                                     info->captures, count, &info->count) != 0) {
        c_regex_match_info_free (info);
        return NULL;
    }
    info->textSize = text.size;
    info->matched = true;
    info->nextOffset = info->captures[0].end;
    if (info->nextOffset == info->captures[0].start && info->nextOffset < info->textSize)
        (void)c_utf8_next (c_string_view_from_data (info->text, info->textSize), info->nextOffset, &info->nextOffset,
                           NULL);
    return info;
}

void c_regex_match_info_free (CRegexMatchInfo* info)
{
    if (info != NULL) {
        c_free (info->text);
        c_free (info->captures);
        pcre2_code_free (info->code);
        c_free (info);
    }
}

bool c_regex_match_info_has_match (const CRegexMatchInfo* info)
{
    return info != NULL && info->matched;
}

CStringView c_regex_match_info_get_subject (const CRegexMatchInfo* info)
{
    if (info == NULL)
        return c_string_view_from_data (NULL, 0);
    return c_string_view_from_data (info->text, info->textSize);
}

size_t c_regex_match_info_count (const CRegexMatchInfo* info)
{
    return info == NULL ? 0 : info->count;
}

int c_regex_match_info_get_capture (const CRegexMatchInfo* info, size_t index, CRegexCapture* capture,
                                    CStringView* value)
{
    if (info == NULL || capture == NULL || value == NULL || !info->matched || index >= info->count) {
        errno = EINVAL;
        return -1;
    }
    *capture = info->captures[index];
    if (capture->start == SIZE_MAX) {
        *value = c_string_view_from_data (NULL, 0);
    } else {
        *value = c_string_view_from_data (info->text + capture->start, capture->end - capture->start);
    }
    return 0;
}

int c_regex_match_info_get_named_capture (const CRegexMatchInfo* info, CStringView name, CRegexCapture* capture,
                                          CStringView* value)
{
    size_t number;

    if (info == NULL || (name.data == NULL && name.size != 0) || name.size == 0 || capture == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_regex_get_string_number_from_code (info->code, name, &number) != 0)
        return -1;
    return c_regex_match_info_get_capture (info, number, capture, value);
}

static char* c_regex_capture_dup (CStringView value)
{
    if (value.data == NULL)
        return c_strdup ("");
    return c_strndup (value.data, value.size);
}

int c_regex_match_info_fetch (const CRegexMatchInfo* info, size_t index, char** value)
{
    CRegexCapture capture;
    CStringView   view;
    char*         copy;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_regex_match_info_get_capture (info, index, &capture, &view) != 0)
        return -1;
    copy = c_regex_capture_dup (view);
    if (copy == NULL)
        return -1;
    *value = copy;
    return 0;
}

int c_regex_match_info_fetch_named (const CRegexMatchInfo* info, CStringView name, char** value)
{
    CRegexCapture capture;
    CStringView   view;
    char*         copy;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_regex_match_info_get_named_capture (info, name, &capture, &view) != 0)
        return -1;
    copy = c_regex_capture_dup (view);
    if (copy == NULL)
        return -1;
    *value = copy;
    return 0;
}

int c_regex_match_info_fetch_all (const CRegexMatchInfo* info, char*** values, size_t* count)
{
    char** result;
    size_t index;

    if (info == NULL || values == NULL || !info->matched) {
        errno = EINVAL;
        return -1;
    }
    if (info->count == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    result = c_malloc_array (info->count + 1, sizeof (*result));
    if (result == NULL)
        return -1;
    for (index = 0; index <= info->count; ++index)
        result[index] = NULL;
    for (index = 0; index < info->count; ++index) {
        CStringView view;

        if (info->captures[index].start == SIZE_MAX)
            view = c_string_view_from_data (NULL, 0);
        else
            view = c_string_view_from_data (info->text + info->captures[index].start,
                                            info->captures[index].end - info->captures[index].start);
        result[index] = c_regex_capture_dup (view);
        if (result[index] == NULL) {
            c_strv_free (result, info->count);
            return -1;
        }
    }
    *values = result;
    if (count != NULL)
        *count = info->count;
    return 0;
}

int c_regex_match_info_fetch_pos (const CRegexMatchInfo* info, size_t index, size_t* start, size_t* end)
{
    CRegexCapture capture;
    CStringView   value;

    if (start == NULL || end == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_regex_match_info_get_capture (info, index, &capture, &value) != 0)
        return -1;
    *start = capture.start;
    *end = capture.end;
    return 0;
}

int c_regex_match_info_fetch_named_pos (const CRegexMatchInfo* info, CStringView name, size_t* start, size_t* end)
{
    CRegexCapture capture;
    CStringView   value;

    if (start == NULL || end == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_regex_match_info_get_named_capture (info, name, &capture, &value) != 0)
        return -1;
    *start = capture.start;
    *end = capture.end;
    return 0;
}

int c_regex_match_info_next (CRegexMatchInfo* info, bool* matched)
{
    pcre2_match_data*    matchData;
    pcre2_match_context* matchContext;
    PCRE2_SIZE*          ovector;
    CRegexCapture*       captures;
    size_t               count;
    size_t               index;
    int                  result;

    if (info == NULL || matched == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!info->matched) {
        *matched = false;
        return 0;
    }
    matchData = pcre2_match_data_create_from_pattern (info->code, NULL);
    matchContext = pcre2_match_context_create (NULL);
    if (matchData == NULL || matchContext == NULL) {
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        errno = ENOMEM;
        return -1;
    }
    pcre2_set_match_limit (matchContext, C_REGEX_MATCH_LIMIT);
    pcre2_set_depth_limit (matchContext, C_REGEX_DEPTH_LIMIT);
    pcre2_set_heap_limit (matchContext, C_REGEX_HEAP_LIMIT);
    result =
        pcre2_match (info->code, (PCRE2_SPTR)info->text, info->textSize, info->nextOffset, 0, matchData, matchContext);
    if (result == PCRE2_ERROR_NOMATCH) {
        info->matched = false;
        *matched = false;
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        return 0;
    }
    if (result < 0) {
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        errno = result == PCRE2_ERROR_NOMEMORY ? ENOMEM : ERANGE;
        return -1;
    }
    count = (size_t)pcre2_get_ovector_count (matchData);
    captures = c_realloc_array (info->captures, count, sizeof (*captures));
    if (captures == NULL) {
        pcre2_match_data_free (matchData);
        pcre2_match_context_free (matchContext);
        return -1;
    }
    info->captures = captures;
    info->count = count;
    ovector = pcre2_get_ovector_pointer (matchData);
    for (index = 0; index < count; ++index) {
        info->captures[index].start = ovector[index * 2] == PCRE2_UNSET ? SIZE_MAX : (size_t)ovector[index * 2];
        info->captures[index].end = ovector[index * 2 + 1] == PCRE2_UNSET ? SIZE_MAX : (size_t)ovector[index * 2 + 1];
    }
    info->nextOffset = info->captures[0].end;
    if (info->nextOffset == info->captures[0].start && info->nextOffset < info->textSize)
        (void)c_utf8_next (c_string_view_from_data (info->text, info->textSize), info->nextOffset, &info->nextOffset,
                           NULL);
    *matched = true;
    pcre2_match_data_free (matchData);
    pcre2_match_context_free (matchContext);
    return 0;
}

static int c_regex_match_context_new (const CRegex* regex, pcre2_match_data** matchData,
                                      pcre2_match_context** matchContext)
{
    *matchData = pcre2_match_data_create_from_pattern (regex->code, NULL);
    *matchContext = pcre2_match_context_create (NULL);
    if (*matchData == NULL || *matchContext == NULL) {
        pcre2_match_data_free (*matchData);
        pcre2_match_context_free (*matchContext);
        errno = ENOMEM;
        return -1;
    }
    pcre2_set_match_limit (*matchContext, C_REGEX_MATCH_LIMIT);
    pcre2_set_depth_limit (*matchContext, C_REGEX_DEPTH_LIMIT);
    pcre2_set_heap_limit (*matchContext, C_REGEX_HEAP_LIMIT);
    return 0;
}

static int c_regex_match_next (const CRegex* regex, CStringView text, size_t offset, pcre2_match_data* matchData,
                               pcre2_match_context* matchContext, size_t* start, size_t* end)
{
    int         result;
    PCRE2_SIZE* ovector;

    result = pcre2_match (regex->code, (PCRE2_SPTR)text.data, text.size, offset, 0, matchData, matchContext);
    if (result == PCRE2_ERROR_NOMATCH)
        return 1;
    if (result < 0) {
        errno = result == PCRE2_ERROR_NOMEMORY ? ENOMEM : ERANGE;
        return -1;
    }
    ovector = pcre2_get_ovector_pointer (matchData);
    *start = (size_t)ovector[0];
    *end = (size_t)ovector[1];
    return 0;
}

static int c_regex_append_replacement (CString* output, const char* replacement, size_t replacementSize,
                                       const char* text, const PCRE2_SIZE* ovector, size_t captureCount,
                                       pcre2_code* code)
{
    size_t index = 0;
    size_t literal = 0;
    while (index < replacementSize) {
        size_t capture = SIZE_MAX;
        size_t digits = 0;
        bool   reference = false;
        if (replacement[index] != '\\') {
            ++index;
            continue;
        }
        if (index + 1 < replacementSize && replacement[index + 1] >= '0' && replacement[index + 1] <= '9') {
            reference = true;
            capture = 0;
            do {
                if (capture > (SIZE_MAX - (size_t)(replacement[index + 1 + digits] - '0')) / 10) {
                    errno = EINVAL;
                    return -1;
                }
                capture = capture * 10 + (size_t)(replacement[index + 1 + digits] - '0');
                ++digits;
            } while (index + 1 + digits < replacementSize && replacement[index + 1 + digits] >= '0' &&
                     replacement[index + 1 + digits] <= '9');
        } else if (index + 4 < replacementSize && replacement[index + 1] == 'g' && replacement[index + 2] == '{') {
            size_t nameEnd = index + 3;
            char*  name;
            int    namedCapture;
            bool   numericName = true;
            reference = true;
            while (nameEnd < replacementSize && replacement[nameEnd] != '}')
                ++nameEnd;
            if (nameEnd == index + 3 || nameEnd >= replacementSize) {
                capture = SIZE_MAX;
                digits = replacementSize - index - 1;
            } else {
                size_t digitIndex;
                capture = 0;
                for (digitIndex = index + 3; digitIndex < nameEnd; ++digitIndex) {
                    if (replacement[digitIndex] < '0' || replacement[digitIndex] > '9') {
                        numericName = false;
                        break;
                    }
                    if (capture > (SIZE_MAX - (size_t)(replacement[digitIndex] - '0')) / 10) {
                        errno = EINVAL;
                        return -1;
                    }
                    capture = capture * 10 + (size_t)(replacement[digitIndex] - '0');
                }
                if (numericName) {
                    digits = nameEnd - index;
                    goto replacement_reference_ready;
                }
                name = c_malloc (nameEnd - (index + 3) + 1);
                if (name == NULL)
                    return -1;
                memcpy (name, replacement + index + 3, nameEnd - (index + 3));
                name[nameEnd - (index + 3)] = '\0';
                namedCapture = pcre2_substring_number_from_name (code, (PCRE2_SPTR)name);
                c_free (name);
                capture = namedCapture < 0 ? SIZE_MAX : (size_t)namedCapture;
                digits = nameEnd - index;
            }
        }
    replacement_reference_ready:
        if (!reference)
            ++index;
        else {
            if (literal < index && c_string_append_length (output, replacement + literal, index - literal) != 0)
                return -1;
            if (capture >= captureCount) {
                errno = EINVAL;
                return -1;
            }
            if (ovector[capture * 2] != PCRE2_SIZE_MAX &&
                c_string_append_length (output, text + ovector[capture * 2],
                                        ovector[capture * 2 + 1] - ovector[capture * 2]) != 0)
                return -1;
            index += digits + 1;
            literal = index;
        }
    }
    if (literal < replacementSize &&
        c_string_append_length (output, replacement + literal, replacementSize - literal) != 0)
        return -1;
    return 0;
}

int c_regex_match_info_expand_references (const CRegexMatchInfo* info, CStringView text, char** result)
{
    CString*    output;
    PCRE2_SIZE* ovector;
    char*       expanded;
    size_t      outputSize;
    size_t      index;
    size_t      errorOffset;

    if (info == NULL || (text.data == NULL && text.size != 0) || result == NULL || !info->matched) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &errorOffset) != 0)
        return -1;
    output = c_string_new_capacity (text.size);
    ovector = c_malloc_array (info->count == 0 ? 1 : info->count * 2, sizeof (*ovector));
    if (output == NULL || ovector == NULL) {
        c_string_free (output);
        c_free (ovector);
        return -1;
    }
    for (index = 0; index < info->count; ++index) {
        ovector[index * 2] = info->captures[index].start == SIZE_MAX ? PCRE2_SIZE_MAX : info->captures[index].start;
        ovector[index * 2 + 1] = info->captures[index].end == SIZE_MAX ? PCRE2_SIZE_MAX : info->captures[index].end;
    }
    if (c_regex_append_replacement (output, text.data == NULL ? "" : text.data, text.size, info->text, ovector,
                                    info->count, info->code) != 0 ||
        c_string_free_to_data (output, &expanded, &outputSize) != 0) {
        c_string_free (output);
        c_free (ovector);
        return -1;
    }
    c_free (ovector);
    *result = expanded;
    return 0;
}

static int c_regex_replace_internal (const CRegex* regex, CStringView text, size_t startOffset, CStringView replacement,
                                     bool expandReferences, char** result, size_t* replacements)
{
    const char*          textData = text.data == NULL ? "" : text.data;
    const char*          replacementData = replacement.data == NULL ? "" : replacement.data;
    CString*             output;
    pcre2_match_data*    matchData;
    pcre2_match_context* matchContext;
    size_t               searchOffset = startOffset;
    size_t               sourceOffset = 0;
    size_t               start;
    size_t               end;
    size_t               nextOffset;
    size_t               count = 0;
    size_t               outputSize;
    uint32_t             codePoint;
    int                  matchResult = 1;

    if (regex == NULL || (text.data == NULL && text.size != 0) || startOffset > text.size ||
        (replacement.data == NULL && replacement.size != 0) || result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &nextOffset) != 0 ||
        c_utf8_validate_with_error (replacement, &nextOffset) != 0)
        return -1;
    if (startOffset > 0 && startOffset < text.size && c_utf8_next (text, startOffset, &nextOffset, &codePoint) != 0)
        return -1;
    output = c_string_new (NULL);
    if (output == NULL)
        return -1;
    if (c_regex_match_context_new (regex, &matchData, &matchContext) != 0) {
        c_string_free (output);
        return -1;
    }
    for (;;) {
        matchResult = c_regex_match_next (regex, c_string_view_from_data (textData, text.size), searchOffset, matchData,
                                          matchContext, &start, &end);
        if (matchResult == 1)
            break;
        if (matchResult != 0 || start < sourceOffset || end < start ||
            c_string_append_length (output, textData + sourceOffset, start - sourceOffset) != 0) {
            c_string_free (output);
            pcre2_match_data_free (matchData);
            pcre2_match_context_free (matchContext);
            return -1;
        }
        if (expandReferences) {
            if (c_regex_append_replacement (output, replacementData, replacement.size, textData,
                                            pcre2_get_ovector_pointer (matchData), pcre2_get_ovector_count (matchData),
                                            regex->code) != 0)
                goto replace_error;
        } else if (c_string_append_length (output, replacementData, replacement.size) != 0) {
            goto replace_error;
        }
        sourceOffset = end;
        ++count;
        if (end > searchOffset)
            searchOffset = end;
        else if (end == text.size)
            break;
        else if (c_utf8_next (c_string_view_from_data (textData, text.size), end, &nextOffset, &codePoint) != 0)
            goto replace_error;
        else
            searchOffset = nextOffset;
    }
    if (c_string_append_length (output, textData + sourceOffset, text.size - sourceOffset) != 0 ||
        c_string_free_to_data (output, result, &outputSize) != 0)
        goto replace_error;
    pcre2_match_data_free (matchData);
    pcre2_match_context_free (matchContext);
    if (replacements != NULL)
        *replacements = count;
    (void)outputSize;
    return 0;

replace_error:
    c_string_free (output);
    pcre2_match_data_free (matchData);
    pcre2_match_context_free (matchContext);
    return -1;
}

int c_regex_replace (const CRegex* regex, CStringView text, CStringView replacement, char** result,
                     size_t* replacements)
{
    return c_regex_replace_internal (regex, text, 0, replacement, true, result, replacements);
}

int c_regex_replace_from (const CRegex* regex, CStringView text, size_t startOffset, CStringView replacement,
                          char** result, size_t* replacements)
{
    return c_regex_replace_internal (regex, text, startOffset, replacement, true, result, replacements);
}

int c_regex_replace_literal (const CRegex* regex, CStringView text, CStringView replacement, char** result,
                             size_t* replacements)
{
    return c_regex_replace_internal (regex, text, 0, replacement, false, result, replacements);
}

int c_regex_replace_literal_from (const CRegex* regex, CStringView text, size_t startOffset, CStringView replacement,
                                  char** result, size_t* replacements)
{
    return c_regex_replace_internal (regex, text, startOffset, replacement, false, result, replacements);
}

int c_regex_check_replacement (CStringView replacement, bool* hasReferences)
{
    size_t index = 0;
    size_t errorOffset;
    bool   references = false;

    if ((replacement.data == NULL && replacement.size != 0) || hasReferences == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (replacement, &errorOffset) != 0)
        return -1;
    while (index < replacement.size) {
        if (replacement.data[index] != '\\') {
            ++index;
            continue;
        }
        if (index + 1 < replacement.size && replacement.data[index + 1] >= '0' && replacement.data[index + 1] <= '9') {
            references = true;
            index += 2;
            while (index < replacement.size && replacement.data[index] >= '0' && replacement.data[index] <= '9')
                ++index;
            continue;
        }
        if (index + 2 < replacement.size && replacement.data[index + 1] == 'g' && replacement.data[index + 2] == '{') {
            size_t end = index + 3;

            while (end < replacement.size && replacement.data[end] != '}')
                ++end;
            if (end == index + 3 || end >= replacement.size) {
                errno = EINVAL;
                return -1;
            }
            references = true;
            index = end + 1;
            continue;
        }
        ++index;
    }
    *hasReferences = references;
    return 0;
}

static int c_regex_split_internal (const CRegex* regex, CStringView text, size_t startOffset, char*** values,
                                   size_t* count)
{
    const char*          textData = text.data == NULL ? "" : text.data;
    CStrvBuilder*        builder;
    pcre2_match_data*    matchData;
    pcre2_match_context* matchContext;
    size_t               searchOffset = startOffset;
    size_t               sourceOffset = startOffset;
    size_t               start;
    size_t               end;
    size_t               nextOffset;
    size_t               resultCount;
    uint32_t             codePoint;
    char*                part = NULL;
    int                  matchResult;

    if (regex == NULL || (text.data == NULL && text.size != 0) || startOffset > text.size || values == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &nextOffset) != 0)
        return -1;
    if (startOffset > 0 && startOffset < text.size && c_utf8_next (text, startOffset, &nextOffset, &codePoint) != 0)
        return -1;
    builder = c_strv_builder_new ();
    if (builder == NULL)
        return -1;
    if (c_regex_match_context_new (regex, &matchData, &matchContext) != 0) {
        c_strv_builder_unref (builder);
        return -1;
    }
    for (;;) {
        matchResult = c_regex_match_next (regex, c_string_view_from_data (textData, text.size), searchOffset, matchData,
                                          matchContext, &start, &end);
        if (matchResult == 1)
            break;
        if (matchResult != 0 || start < sourceOffset || end < start)
            goto split_error;
        part = c_string_view_to_cstr (c_string_view_from_data (textData + sourceOffset, start - sourceOffset));
        if (part == NULL || c_strv_builder_add_take (builder, part) != 0)
            goto split_error;
        part = NULL;
        sourceOffset = end;
        if (end > searchOffset)
            searchOffset = end;
        else if (end == text.size)
            break;
        else if (c_utf8_next (c_string_view_from_data (textData, text.size), end, &nextOffset, &codePoint) != 0)
            goto split_error;
        else
            searchOffset = nextOffset;
    }
    part = c_string_view_to_cstr (c_string_view_from_data (textData + sourceOffset, text.size - sourceOffset));
    if (part == NULL || c_strv_builder_add_take (builder, part) != 0)
        goto split_error;
    part = NULL;
    pcre2_match_data_free (matchData);
    pcre2_match_context_free (matchContext);
    matchResult = c_strv_builder_end (builder, values, &resultCount);
    if (matchResult == 0 && count != NULL)
        *count = resultCount;
    c_strv_builder_unref (builder);
    return matchResult;

split_error:
    c_free (part);
    pcre2_match_data_free (matchData);
    pcre2_match_context_free (matchContext);
    c_strv_builder_unref (builder);
    return -1;
}

int c_regex_split (const CRegex* regex, CStringView text, char*** values, size_t* count)
{
    return c_regex_split_internal (regex, text, 0, values, count);
}

int c_regex_split_from (const CRegex* regex, CStringView text, size_t startOffset, char*** values, size_t* count)
{
    return c_regex_split_internal (regex, text, startOffset, values, count);
}
