#include "regex.h"

#include <clib/memory.h>

#include "utf8.h"

#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>

#include <errno.h>
#include <stdint.h>

#define C_REGEX_MATCH_LIMIT 1000000U
#define C_REGEX_DEPTH_LIMIT 10000U
#define C_REGEX_HEAP_LIMIT 8192U

struct _CRegex
{
    pcre2_code* code;
};

struct _CRegexMatchInfo
{
    char*          text;
    size_t         textSize;
    CRegexCapture* captures;
    size_t         count;
    bool           matched;
};

CRegex* c_regex_new (CStringView pattern, size_t* errorOffset)
{
    CRegex*     regex;
    pcre2_code* code;
    PCRE2_SIZE  pcreErrorOffset;
    int         pcreError;

    if ((pattern.data == NULL && pattern.size != 0) || errorOffset == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_utf8_validate_with_error (pattern, errorOffset) != 0) {
        return NULL;
    }
    code = pcre2_compile ((PCRE2_SPTR)pattern.data, pattern.size, PCRE2_UTF | PCRE2_UCP, &pcreError, &pcreErrorOffset,
                          NULL);
    if (code == NULL) {
        *errorOffset = (size_t)pcreErrorOffset;
        errno = pcreError == PCRE2_ERROR_NOMEMORY ? ENOMEM : EILSEQ;
        return NULL;
    }
    regex = c_malloc (sizeof (*regex));
    if (regex == NULL) {
        pcre2_code_free (code);
        return NULL;
    }
    regex->code = code;
    *errorOffset = pattern.size;
    return regex;
}

void c_regex_free (CRegex* regex)
{
    if (regex != NULL) {
        pcre2_code_free (regex->code);
        c_free (regex);
    }
}

int c_regex_match (const CRegex* regex, CStringView text, bool* matched)
{
    pcre2_match_data*    matchData;
    pcre2_match_context* matchContext;
    int                  result;
    size_t               errorOffset;

    if (regex == NULL || (text.data == NULL && text.size != 0) || matched == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &errorOffset) != 0) {
        return -1;
    }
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
    result = pcre2_match (regex->code, (PCRE2_SPTR)text.data, text.size, 0, 0, matchData, matchContext);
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
    pcre2_match_data*    matchData;
    pcre2_match_context* matchContext;
    PCRE2_SIZE*          ovector;
    PCRE2_SIZE           captureCount;
    int                  result;
    size_t               errorOffset;
    size_t               index;

    if (regex == NULL || (text.data == NULL && text.size != 0) || count == NULL ||
        (captures == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &errorOffset) != 0) {
        return -1;
    }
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
    result = pcre2_match (regex->code, (PCRE2_SPTR)text.data, text.size, 0, 0, matchData, matchContext);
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
    CRegexMatchInfo* info;
    size_t           count;

    if (regex == NULL || (text.data == NULL && text.size != 0)) {
        errno = EINVAL;
        return NULL;
    }
    if (c_regex_match_captures (regex, text, NULL, 0, &count) == 0) {
        info = c_malloc0 (sizeof (*info));
        if (info == NULL) {
            return NULL;
        }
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
    info->text = c_memdup (text.data, text.size + 1);
    info->captures = c_malloc_array (count, sizeof (*info->captures));
    if (info->text == NULL || info->captures == NULL) {
        c_regex_match_info_free (info);
        return NULL;
    }
    info->text[text.size] = '\0';
    if (c_regex_match_captures (regex, c_string_view_from_data (info->text, text.size), info->captures, count,
                                &info->count) != 0) {
        c_regex_match_info_free (info);
        return NULL;
    }
    info->textSize = text.size;
    info->matched = true;
    return info;
}

void c_regex_match_info_free (CRegexMatchInfo* info)
{
    if (info != NULL) {
        c_free (info->text);
        c_free (info->captures);
        c_free (info);
    }
}

bool c_regex_match_info_has_match (const CRegexMatchInfo* info)
{
    return info != NULL && info->matched;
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
