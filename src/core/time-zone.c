#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "time-zone.h"

#include "timezone.h"

#include "format.h"
#include "memory.h"
#include "ref-count.h"
#include "string-util.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(_WIN32)
#include <unistd.h>
#endif

struct _CTimeZoneRules
{
    CAtomicRefCount references;
    char*           identifier;
    int64_t*        transitions;
    uint8_t*        transitionTypes;
    int32_t*        offsets;
    bool*           daylight;
    char*           abbreviations;
    uint8_t*        abbreviationIndices;
    uint32_t        abbreviationCount;
    uint32_t        transitionCount;
    uint32_t        typeCount;
};

static uint32_t c_timezone_be32 (const unsigned char* data)
{
    return ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) | ((uint32_t)data[2] << 8) | data[3];
}

static int64_t c_timezone_be64 (const unsigned char* data)
{
    uint64_t value = 0;
    size_t   index;
    for (index = 0; index != 8; ++index)
        value = (value << 8) | data[index];
    return (int64_t)value;
}

static size_t c_timezone_block_size (uint32_t transitionCount, uint32_t typeCount, uint32_t charCount,
                                     uint32_t leapCount, uint32_t standardCount, uint32_t gmtCount, size_t timeSize)
{
    return (size_t)transitionCount * timeSize + transitionCount + (size_t)typeCount * 6 + charCount +
           (size_t)leapCount * (timeSize + 4) + standardCount + gmtCount;
}

int c_timezone_init_fixed (CTimeZone* timezone, int32_t offsetSeconds)
{
    if (timezone == NULL || offsetSeconds < -86400 || offsetSeconds > 86400) {
        errno = EINVAL;
        return -1;
    }
    timezone->offsetSeconds = offsetSeconds;
    return 0;
}

int c_timezone_init_utc (CTimeZone* timezone)
{
    return c_timezone_init_fixed (timezone, 0);
}

int c_timezone_init_current (CTimeZone* timezone)
{
    int32_t offsetSeconds;

    if (timezone == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timezone_current_offset (&offsetSeconds) != 0)
        return -1;
    timezone->offsetSeconds = offsetSeconds;
    return 0;
}

int c_timezone_get_offset (const CTimeZone* timezone, int32_t* offsetSeconds)
{
    if (timezone == NULL || offsetSeconds == NULL) {
        errno = EINVAL;
        return -1;
    }
    *offsetSeconds = timezone->offsetSeconds;
    return 0;
}

bool c_timezone_equal (const CTimeZone* left, const CTimeZone* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return false;
    }
    return left->offsetSeconds == right->offsetSeconds;
}

size_t c_timezone_hash (const CTimeZone* timezone)
{
    uint32_t hash;

    if (timezone == NULL) {
        errno = EINVAL;
        return 0;
    }
    hash = UINT32_C (2166136261);
    hash ^= (uint32_t)timezone->offsetSeconds;
    hash *= UINT32_C (16777619);
    return (size_t)hash;
}

CTimeZoneRules* c_timezone_rules_new (const char* name)
{
    char*                path;
    FILE*                file;
    long                 fileSize;
    unsigned char*       data;
    CTimeZoneRules*      rules;
    uint32_t             transitionCount;
    uint32_t             typeCount;
    uint32_t             charCount;
    uint32_t             leapCount;
    uint32_t             standardCount;
    uint32_t             gmtCount;
    size_t               secondHeader;
    size_t               cursor;
    size_t               index;
    const unsigned char* header;

    if (name == NULL || name[0] == '\0' || name[0] == '/' || strstr (name, "..") != NULL ||
        strchr (name, '\\') != NULL) {
        errno = EINVAL;
        return NULL;
    }
    path = c_malloc (strlen ("/usr/share/zoneinfo/") + strlen (name) + 1);
    if (path == NULL)
        return NULL;
    strcpy (path, "/usr/share/zoneinfo/");
    strcat (path, name);
    file = fopen (path, "rb");
    c_free (path);
    if (file == NULL)
        return NULL;
    if (fseek (file, 0, SEEK_END) != 0 || (fileSize = ftell (file)) < 44 || fseek (file, 0, SEEK_SET) != 0 ||
        (size_t)fileSize > 16 * 1024 * 1024) {
        fclose (file);
        errno = EINVAL;
        return NULL;
    }
    data = c_malloc ((size_t)fileSize);
    if (data == NULL) {
        fclose (file);
        return NULL;
    }
    if (fread (data, 1, (size_t)fileSize, file) != (size_t)fileSize) {
        fclose (file);
        c_free (data);
        errno = EIO;
        return NULL;
    }
    fclose (file);
    if (memcmp (data, "TZif", 4) != 0 || (data[4] != '2' && data[4] != '3')) {
        c_free (data);
        errno = ENOTSUP;
        return NULL;
    }
    transitionCount = c_timezone_be32 (data + 32);
    typeCount = c_timezone_be32 (data + 36);
    charCount = c_timezone_be32 (data + 40);
    leapCount = c_timezone_be32 (data + 28);
    standardCount = c_timezone_be32 (data + 24);
    gmtCount = c_timezone_be32 (data + 20);
    secondHeader =
        44 + c_timezone_block_size (transitionCount, typeCount, charCount, leapCount, standardCount, gmtCount, 4);
    if (secondHeader + 44 > (size_t)fileSize || memcmp (data + secondHeader, "TZif", 4) != 0) {
        c_free (data);
        errno = EINVAL;
        return NULL;
    }
    header = data + secondHeader;
    transitionCount = c_timezone_be32 (header + 32);
    typeCount = c_timezone_be32 (header + 36);
    charCount = c_timezone_be32 (header + 40);
    leapCount = c_timezone_be32 (header + 28);
    standardCount = c_timezone_be32 (header + 24);
    gmtCount = c_timezone_be32 (header + 20);
    cursor = secondHeader + 44;
    if (typeCount == 0 ||
        cursor + c_timezone_block_size (transitionCount, typeCount, charCount, leapCount, standardCount, gmtCount, 8) >
            (size_t)fileSize) {
        c_free (data);
        errno = EINVAL;
        return NULL;
    }
    rules = c_calloc (1, sizeof (*rules));
    if (rules == NULL) {
        c_free (data);
        return NULL;
    }
    c_atomic_ref_count_init (&rules->references);
    rules->identifier = c_strdup (name);
    if (rules->identifier == NULL) {
        c_timezone_rules_free (rules);
        c_free (data);
        return NULL;
    }
    rules->transitionCount = transitionCount;
    rules->typeCount = typeCount;
    rules->transitions = transitionCount == 0 ? NULL : c_malloc (transitionCount * sizeof (*rules->transitions));
    rules->transitionTypes =
        transitionCount == 0 ? NULL : c_malloc (transitionCount * sizeof (*rules->transitionTypes));
    rules->offsets = c_malloc (typeCount * sizeof (*rules->offsets));
    rules->daylight = c_malloc (typeCount * sizeof (*rules->daylight));
    rules->abbreviationIndices = c_malloc (typeCount * sizeof (*rules->abbreviationIndices));
    rules->abbreviationCount = charCount;
    rules->abbreviations = charCount == 0 ? NULL : c_malloc (charCount + 1);
    if ((transitionCount != 0 && (rules->transitions == NULL || rules->transitionTypes == NULL)) ||
        rules->offsets == NULL || rules->daylight == NULL || rules->abbreviationIndices == NULL ||
        (charCount != 0 && rules->abbreviations == NULL)) {
        c_timezone_rules_free (rules);
        c_free (data);
        return NULL;
    }
    if (charCount != 0)
        memcpy (rules->abbreviations,
                data + cursor + (size_t)transitionCount * 8 + transitionCount + (size_t)typeCount * 6, charCount);
    for (index = 0; index != transitionCount; ++index)
        rules->transitions[index] = c_timezone_be64 (data + cursor + index * 8);
    cursor += (size_t)transitionCount * 8;
    if (transitionCount != 0)
        memcpy (rules->transitionTypes, data + cursor, transitionCount);
    cursor += transitionCount;
    for (index = 0; index != typeCount; ++index) {
        rules->offsets[index] = (int32_t)c_timezone_be32 (data + cursor);
        rules->daylight[index] = data[cursor + 4] != 0;
        rules->abbreviationIndices[index] = data[cursor + 5];
        cursor += 6;
    }
    if (charCount != 0)
        rules->abbreviations[charCount] = '\0';
    c_free (data);
    return rules;
}

CTimeZoneRules* c_timezone_rules_new_identifier (const char* identifier)
{
    return c_timezone_rules_new (identifier);
}

CTimeZoneRules* c_timezone_rules_new_utc (void)
{
    return c_timezone_rules_new ("UTC");
}

CTimeZoneRules* c_timezone_rules_new_local (void)
{
    const char* zoneName;

    zoneName = getenv ("TZ");
    if (zoneName != NULL && zoneName[0] != '\0') {
        if (zoneName[0] == ':')
            ++zoneName;
        if (zoneName[0] != '\0')
            return c_timezone_rules_new (zoneName);
    }
#if !defined(_WIN32)
    {
        char              target[4096];
        ssize_t           length;
        static const char prefix[] = "/usr/share/zoneinfo/";

        length = readlink ("/etc/localtime", target, sizeof (target) - 1);
        if (length > (ssize_t)sizeof (prefix) - 1 && (size_t)length < sizeof (target) &&
            memcmp (target, prefix, sizeof (prefix) - 1) == 0) {
            target[length] = '\0';
            return c_timezone_rules_new (target + sizeof (prefix) - 1);
        }
    }
#endif
    errno = ENOTSUP;
    return NULL;
}

CTimeZoneRules* c_timezone_rules_new_offset (int32_t offsetSeconds)
{
    CTimeZoneRules* rules;
    char*           identifier;
    int32_t         absoluteOffset;
    uint32_t        index;

    if (offsetSeconds < -86400 || offsetSeconds > 86400) {
        errno = EINVAL;
        return NULL;
    }
    rules = c_timezone_rules_new_utc ();
    if (rules == NULL)
        return NULL;
    absoluteOffset = offsetSeconds < 0 ? -offsetSeconds : offsetSeconds;
    identifier = c_strdup_printf ("UTC%c%02d:%02d", offsetSeconds < 0 ? '-' : '+', absoluteOffset / 3600,
                                  (absoluteOffset % 3600) / 60);
    if (identifier == NULL) {
        c_timezone_rules_free (rules);
        return NULL;
    }
    c_free (rules->identifier);
    rules->identifier = identifier;
    for (index = 0; index != rules->typeCount; ++index) {
        rules->offsets[index] = offsetSeconds;
        rules->daylight[index] = false;
    }
    return rules;
}

CTimeZoneRules* c_timezone_rules_ref (CTimeZoneRules* rules)
{
    if (rules == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_atomic_ref_count_inc (&rules->references);
    return rules;
}

void c_timezone_rules_unref (CTimeZoneRules* rules)
{
    if (rules == NULL)
        return;
    if (!c_atomic_ref_count_dec (&rules->references))
        return;
    c_free (rules->identifier);
    c_free (rules->transitions);
    c_free (rules->transitionTypes);
    c_free (rules->offsets);
    c_free (rules->daylight);
    c_free (rules->abbreviations);
    c_free (rules->abbreviationIndices);
    c_free (rules);
}

void c_timezone_rules_free (CTimeZoneRules* rules)
{
    c_timezone_rules_unref (rules);
}

const char* c_timezone_rules_get_identifier (const CTimeZoneRules* rules)
{
    return rules == NULL ? NULL : rules->identifier;
}

int c_timezone_rules_get_abbreviation (const CTimeZoneRules* rules, int64_t unixSeconds, const char** abbreviation)
{
    uint32_t left;
    uint32_t right;
    uint32_t typeIndex = 0;
    uint8_t  index;
    int32_t  offset;
    bool     isDst;

    if (rules == NULL || abbreviation == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timezone_rules_get_offset (rules, unixSeconds, &offset, &isDst) != 0)
        return -1;
    (void)offset;
    (void)isDst;
    left = 0;
    right = rules->transitionCount;
    while (left < right) {
        uint32_t middle = left + (right - left) / 2;
        if (rules->transitions[middle] <= unixSeconds) {
            typeIndex = rules->transitionTypes[middle];
            left = middle + 1;
        } else {
            right = middle;
        }
    }
    if (typeIndex >= rules->typeCount || rules->abbreviations == NULL) {
        errno = ENOENT;
        return -1;
    }
    index = rules->abbreviationIndices[typeIndex];
    if (index >= rules->abbreviationCount) {
        errno = EINVAL;
        return -1;
    }
    *abbreviation = rules->abbreviations + index;
    return 0;
}

int c_timezone_rules_get_offset (const CTimeZoneRules* rules, int64_t unixSeconds, int32_t* offsetSeconds, bool* isDst)
{
    uint32_t left;
    uint32_t right;
    uint32_t typeIndex = 0;

    if (rules == NULL || offsetSeconds == NULL || isDst == NULL) {
        errno = EINVAL;
        return -1;
    }
    left = 0;
    right = rules->transitionCount;
    while (left < right) {
        uint32_t middle = left + (right - left) / 2;
        if (rules->transitions[middle] <= unixSeconds) {
            typeIndex = rules->transitionTypes[middle];
            left = middle + 1;
        } else {
            right = middle;
        }
    }
    if (typeIndex >= rules->typeCount) {
        errno = EINVAL;
        return -1;
    }
    *offsetSeconds = rules->offsets[typeIndex];
    *isDst = rules->daylight[typeIndex];
    return 0;
}

int c_timezone_rules_is_daylight_savings (const CTimeZoneRules* rules, int64_t unixSeconds, bool* isDst)
{
    int32_t offsetSeconds;

    return c_timezone_rules_get_offset (rules, unixSeconds, &offsetSeconds, isDst);
}

int c_timezone_rules_get_interval (const CTimeZoneRules* rules, int64_t unixSeconds, int64_t* startSeconds,
                                   int64_t* endSeconds, int32_t* offsetSeconds, bool* isDst)
{
    uint32_t left;
    uint32_t right;
    uint32_t typeIndex = 0;
    int64_t  start = INT64_MIN;
    int64_t  end = INT64_MAX;

    if (rules == NULL || startSeconds == NULL || endSeconds == NULL || offsetSeconds == NULL || isDst == NULL) {
        errno = EINVAL;
        return -1;
    }
    left = 0;
    right = rules->transitionCount;
    while (left < right) {
        uint32_t middle = left + (right - left) / 2;
        if (rules->transitions[middle] <= unixSeconds) {
            typeIndex = rules->transitionTypes[middle];
            start = rules->transitions[middle];
            left = middle + 1;
        } else {
            end = rules->transitions[middle];
            right = middle;
        }
    }
    if (typeIndex >= rules->typeCount) {
        errno = EINVAL;
        return -1;
    }
    *startSeconds = start;
    *endSeconds = end;
    *offsetSeconds = rules->offsets[typeIndex];
    *isDst = rules->daylight[typeIndex];
    return 0;
}

int c_timezone_rules_get_transition_count (const CTimeZoneRules* rules, size_t* count)
{
    if (rules == NULL || count == NULL) {
        errno = EINVAL;
        return -1;
    }
    *count = rules->transitionCount;
    return 0;
}

int c_timezone_rules_get_transition (const CTimeZoneRules* rules, size_t index, int64_t* transitionSeconds,
                                     int32_t* oldOffsetSeconds, int32_t* newOffsetSeconds, bool* newIsDst)
{
    uint32_t oldType;
    uint32_t newType;

    if (rules == NULL || transitionSeconds == NULL || oldOffsetSeconds == NULL || newOffsetSeconds == NULL ||
        newIsDst == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index >= rules->transitionCount) {
        errno = ERANGE;
        return -1;
    }
    newType = rules->transitionTypes[index];
    oldType = index == 0 ? 0 : rules->transitionTypes[index - 1];
    if (oldType >= rules->typeCount || newType >= rules->typeCount) {
        errno = EINVAL;
        return -1;
    }
    *transitionSeconds = rules->transitions[index];
    *oldOffsetSeconds = rules->offsets[oldType];
    *newOffsetSeconds = rules->offsets[newType];
    *newIsDst = rules->daylight[newType];
    return 0;
}

int c_timezone_rules_get_next_transition (const CTimeZoneRules* rules, int64_t unixSeconds, int64_t* transitionSeconds,
                                          int32_t* oldOffsetSeconds, int32_t* newOffsetSeconds, bool* newIsDst)
{
    uint32_t left;
    uint32_t right;
    uint32_t index;
    uint32_t oldType;
    uint32_t newType;

    if (rules == NULL || transitionSeconds == NULL || oldOffsetSeconds == NULL || newOffsetSeconds == NULL ||
        newIsDst == NULL) {
        errno = EINVAL;
        return -1;
    }
    left = 0;
    right = rules->transitionCount;
    while (left < right) {
        uint32_t middle = left + (right - left) / 2;
        if (rules->transitions[middle] <= unixSeconds)
            left = middle + 1;
        else
            right = middle;
    }
    if (left == rules->transitionCount) {
        errno = ENOENT;
        return -1;
    }
    index = left;
    newType = rules->transitionTypes[index];
    oldType = index == 0 ? 0 : rules->transitionTypes[index - 1];
    if (oldType >= rules->typeCount || newType >= rules->typeCount) {
        errno = EINVAL;
        return -1;
    }
    *transitionSeconds = rules->transitions[index];
    *oldOffsetSeconds = rules->offsets[oldType];
    *newOffsetSeconds = rules->offsets[newType];
    *newIsDst = rules->daylight[newType];
    return 0;
}

int c_timezone_rules_get_previous_transition (const CTimeZoneRules* rules, int64_t unixSeconds,
                                              int64_t* transitionSeconds, int32_t* oldOffsetSeconds,
                                              int32_t* newOffsetSeconds, bool* newIsDst)
{
    uint32_t left;
    uint32_t right;
    uint32_t index;
    uint32_t oldType;
    uint32_t newType;

    if (rules == NULL || transitionSeconds == NULL || oldOffsetSeconds == NULL || newOffsetSeconds == NULL ||
        newIsDst == NULL) {
        errno = EINVAL;
        return -1;
    }
    left = 0;
    right = rules->transitionCount;
    while (left < right) {
        uint32_t middle = left + (right - left) / 2;
        if (rules->transitions[middle] < unixSeconds)
            left = middle + 1;
        else
            right = middle;
    }
    if (left == 0) {
        errno = ENOENT;
        return -1;
    }
    index = left - 1;
    newType = rules->transitionTypes[index];
    oldType = index == 0 ? 0 : rules->transitionTypes[index - 1];
    if (oldType >= rules->typeCount || newType >= rules->typeCount) {
        errno = EINVAL;
        return -1;
    }
    *transitionSeconds = rules->transitions[index];
    *oldOffsetSeconds = rules->offsets[oldType];
    *newOffsetSeconds = rules->offsets[newType];
    *newIsDst = rules->daylight[newType];
    return 0;
}

int c_timezone_rules_get_offsets (const CTimeZoneRules* rules, int32_t* offsets, size_t capacity, size_t* count)
{
    size_t index;
    size_t unique = 0;

    if (rules == NULL || count == NULL || (capacity != 0 && offsets == NULL)) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index != rules->typeCount; ++index) {
        size_t previous;
        bool   seen = false;
        for (previous = 0; previous != index; ++previous)
            if (rules->offsets[previous] == rules->offsets[index])
                seen = true;
        if (seen)
            continue;
        if (unique < capacity)
            offsets[unique] = rules->offsets[index];
        ++unique;
    }
    *count = unique;
    if (capacity < unique) {
        errno = ERANGE;
        return -1;
    }
    return 0;
}
