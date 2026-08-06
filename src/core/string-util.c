#include "string-util.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

char* c_strdup (const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_strndup (text, strlen (text));
}

char* c_strndup (const char* text, size_t maxLength)
{
    size_t length;
    size_t capacity;
    char*  copy;

    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    length = 0;
    while (length < maxLength && text[length] != '\0') {
        ++length;
    }
    if (c_size_add_checked (length, 1, &capacity) != 0) {
        return NULL;
    }
    copy = (char*)c_malloc (capacity);
    if (copy == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    memcpy (copy, text, length);
    copy[length] = '\0';
    return copy;
}

char* c_strnfill (size_t length, char fillChar)
{
    char* result;

    if (length == SIZE_MAX) {
        errno = EOVERFLOW;
        return NULL;
    }
    result = (char*)c_malloc (length + 1u);
    if (result == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    memset (result, fillChar, length);
    result[length] = '\0';
    return result;
}

char* c_stpcpy (char* destination, const char* source)
{
    size_t size;

    if (destination == NULL || source == NULL) {
        errno = EINVAL;
        return NULL;
    }
    size = strlen (source);
    memcpy (destination, source, size + 1u);
    return destination + size;
}

size_t c_strlcpy (char* destination, const char* source, size_t size)
{
    size_t sourceSize;
    size_t copySize;

    if (source == NULL || (destination == NULL && size != 0)) {
        errno = EINVAL;
        return 0;
    }
    sourceSize = strlen (source);
    if (size == 0) {
        return sourceSize;
    }
    copySize = sourceSize < size - 1u ? sourceSize : size - 1u;
    memcpy (destination, source, copySize);
    destination[copySize] = '\0';
    return sourceSize;
}

size_t c_strlcat (char* destination, const char* source, size_t size)
{
    size_t destinationSize = 0;
    size_t sourceSize;
    size_t available;
    size_t copySize;

    if (destination == NULL || source == NULL) {
        errno = EINVAL;
        return 0;
    }
    while (destinationSize < size && destination[destinationSize] != '\0') {
        ++destinationSize;
    }
    sourceSize = strlen (source);
    if (destinationSize == size) {
        return size + sourceSize;
    }
    available = size - destinationSize;
    copySize = sourceSize < available - 1u ? sourceSize : available - 1u;
    memcpy (destination + destinationSize, source, copySize);
    destination[destinationSize + copySize] = '\0';
    return destinationSize + sourceSize;
}

const char* c_strstr_len (const char* haystack, int64_t haystackLength, const char* needle)
{
    size_t needleSize;
    size_t limit;
    size_t index;

    if (haystack == NULL || needle == NULL || haystackLength < -1) {
        errno = EINVAL;
        return NULL;
    }
    if (haystackLength == -1) {
        return strstr (haystack, needle);
    }
    needleSize = strlen (needle);
    limit = (size_t)haystackLength;
    for (index = 0; index < limit; ++index) {
        if (haystack[index] == '\0') {
            limit = index;
            break;
        }
    }
    if (needleSize == 0) {
        return haystack;
    }
    if (needleSize > limit) {
        return NULL;
    }
    for (index = 0; index + needleSize <= limit; ++index) {
        if (memcmp (haystack + index, needle, needleSize) == 0) {
            return haystack + index;
        }
    }
    return NULL;
}

const char* c_strrstr (const char* haystack, const char* needle)
{
    size_t haystackSize;
    size_t needleSize;
    size_t index;

    if (haystack == NULL || needle == NULL) {
        errno = EINVAL;
        return NULL;
    }
    haystackSize = strlen (haystack);
    needleSize = strlen (needle);
    if (needleSize == 0) {
        return haystack + haystackSize;
    }
    if (needleSize > haystackSize) {
        return NULL;
    }
    index = haystackSize - needleSize + 1u;
    while (index > 0) {
        --index;
        if (memcmp (haystack + index, needle, needleSize) == 0) {
            return haystack + index;
        }
    }
    return NULL;
}

char* c_strreverse (char* text)
{
    size_t left;
    size_t right;

    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    left = 0;
    right = strlen (text);
    while (left < right) {
        char value;

        --right;
        value = text[left];
        text[left] = text[right];
        text[right] = value;
        ++left;
    }
    return text;
}

size_t c_str_hash (const void* text)
{
    const unsigned char* cursor = (const unsigned char*)text;
    size_t               hash = (size_t)2166136261u;

    if (text == NULL) {
        errno = EINVAL;
        return 0;
    }
    while (*cursor != '\0') {
        hash ^= *cursor++;
        hash *= (size_t)16777619u;
    }
    return hash;
}

bool c_str_equal (const void* left, const void* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return false;
    }
    return strcmp ((const char*)left, (const char*)right) == 0;
}

static unsigned char c_ascii_tolower_byte (unsigned char value)
{
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z')
        return (unsigned char)(value - (unsigned char)'A' + (unsigned char)'a');
    return value;
}

int c_ascii_strncasecmp (const char* left, const char* right, size_t size)
{
    size_t index;

    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return 0;
    }
    for (index = 0; index < size; ++index) {
        unsigned char leftByte = c_ascii_tolower_byte ((unsigned char)left[index]);
        unsigned char rightByte = c_ascii_tolower_byte ((unsigned char)right[index]);

        if (leftByte != rightByte || leftByte == '\0' || rightByte == '\0')
            return (int)leftByte - (int)rightByte;
    }
    return 0;
}

int c_ascii_strcasecmp (const char* left, const char* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return 0;
    }
    while (*left != '\0' && *right != '\0') {
        unsigned char leftByte = c_ascii_tolower_byte ((unsigned char)*left);
        unsigned char rightByte = c_ascii_tolower_byte ((unsigned char)*right);

        if (leftByte != rightByte)
            return (int)leftByte - (int)rightByte;
        ++left;
        ++right;
    }
    return (int)c_ascii_tolower_byte ((unsigned char)*left) - (int)c_ascii_tolower_byte ((unsigned char)*right);
}

bool c_str_is_ascii (const char* text)
{
    const unsigned char* cursor = (const unsigned char*)text;

    if (text == NULL) {
        errno = EINVAL;
        return false;
    }
    while (*cursor != '\0') {
        if (*cursor > 0x7f)
            return false;
        ++cursor;
    }
    return true;
}

bool c_str_has_prefix (const char* text, const char* prefix)
{
    size_t prefixSize;
    if (text == NULL || prefix == NULL) {
        errno = EINVAL;
        return false;
    }
    prefixSize = strlen (prefix);
    return strlen (text) >= prefixSize && memcmp (text, prefix, prefixSize) == 0;
}

bool c_str_has_suffix (const char* text, const char* suffix)
{
    size_t textSize;
    size_t suffixSize;
    if (text == NULL || suffix == NULL) {
        errno = EINVAL;
        return false;
    }
    textSize = strlen (text);
    suffixSize = strlen (suffix);
    return textSize >= suffixSize && memcmp (text + textSize - suffixSize, suffix, suffixSize) == 0;
}

int c_str_compare (const char* left, const char* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return 0;
    }
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return (int)(unsigned char)*left - (int)(unsigned char)*right;
}

void c_strv_free (char** values, size_t count)
{
    size_t index;

    if (values == NULL) {
        return;
    }
    for (index = 0; index < count; ++index) {
        c_free (values[index]);
    }
    c_free ((void*)values);
}

void c_strfreev (char** values)
{
    if (values != NULL)
        c_strv_free (values, c_strv_length ((const char* const*)values));
}

size_t c_strv_length (const char* const* values)
{
    size_t count = 0;

    if (values == NULL) {
        errno = EINVAL;
        return 0;
    }
    while (values[count] != NULL)
        ++count;
    return count;
}

bool c_strv_contains (const char* const* values, const char* text)
{
    size_t index;

    if (values == NULL || text == NULL) {
        errno = EINVAL;
        return false;
    }
    for (index = 0; values[index] != NULL; ++index)
        if (strcmp (values[index], text) == 0)
            return true;
    return false;
}

bool c_strv_equal (const char* const* left, const char* const* right)
{
    size_t index;

    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return false;
    }
    for (index = 0; left[index] != NULL && right[index] != NULL; ++index)
        if (strcmp (left[index], right[index]) != 0)
            return false;
    return left[index] == NULL && right[index] == NULL;
}

char** c_strv_copy (const char* const* values, size_t count)
{
    size_t index;
    size_t capacity;
    char** copy;

    if (values == NULL && count != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_add_checked (count, 1, &capacity) != 0) {
        return NULL;
    }
    copy = (char**)c_calloc_array (capacity, sizeof (*copy));
    if (copy == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    for (index = 0; index < count; ++index) {
        if (values[index] == NULL) {
            errno = EINVAL;
            c_strv_free (copy, index);
            return NULL;
        }
        copy[index] = c_strdup (values[index]);
        if (copy[index] == NULL) {
            c_strv_free (copy, index);
            return NULL;
        }
    }
    return copy;
}

char** c_strdupv (const char* const* values)
{
    if (values == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_strv_copy (values, c_strv_length (values));
}

char** c_str_split (const char* text, const char* delimiter, size_t maxParts, size_t* count)
{
    size_t      delimiterSize;
    size_t      partCount;
    size_t      capacity;
    size_t      index;
    const char* begin;
    const char* end;
    const char* position;
    char**      parts;

    if (text == NULL || delimiter == NULL || delimiter[0] == '\0' || count == NULL) {
        errno = EINVAL;
        return NULL;
    }
    delimiterSize = strlen (delimiter);
    partCount = 1;
    position = text;
    while ((maxParts == 0 || partCount < maxParts) && (position = strstr (position, delimiter)) != NULL) {
        ++partCount;
        position += delimiterSize;
    }
    if (c_size_add_checked (partCount, 1, &capacity) != 0) {
        return NULL;
    }
    parts = (char**)c_calloc_array (capacity, sizeof (*parts));
    if (parts == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    begin = text;
    for (index = 0; index + 1 < partCount; ++index) {
        end = strstr (begin, delimiter);
        parts[index] = c_strndup (begin, (size_t)(end - begin));
        if (parts[index] == NULL) {
            c_strv_free (parts, index);
            return NULL;
        }
        begin = end + delimiterSize;
    }
    parts[index] = c_strdup (begin);
    if (parts[index] == NULL) {
        c_strv_free (parts, index);
        return NULL;
    }
    *count = partCount;
    return parts;
}

char** c_str_split_set (const char* text, const char* delimiters, size_t maxParts, size_t* count)
{
    size_t partCount = 1;
    size_t index;
    size_t start = 0;
    size_t textSize;
    char** result;
    if (text == NULL || delimiters == NULL || delimiters[0] == '\0' || count == NULL) {
        errno = EINVAL;
        return NULL;
    }
    textSize = strlen (text);
    for (index = 0; index < textSize && (maxParts == 0 || partCount < maxParts); ++index)
        if (strchr (delimiters, text[index]) != NULL)
            ++partCount;
    result = (char**)c_calloc_array (partCount + 1, sizeof (*result));
    if (result == NULL)
        return NULL;
    partCount = 0;
    for (index = 0; index <= textSize; ++index) {
        if (index == textSize ||
            (strchr (delimiters, text[index]) != NULL && (maxParts == 0 || partCount + 1 < maxParts))) {
            result[partCount] = c_strndup (text + start, index - start);
            if (result[partCount] == NULL) {
                c_strv_free (result, partCount);
                return NULL;
            }
            ++partCount;
            start = index + 1;
        }
    }
    *count = partCount;
    return result;
}

static bool c_str_trim_char (char value, const char* delimiters)
{
    return strchr (delimiters == NULL ? " \t\r\n" : delimiters, value) != NULL;
}

static char* c_str_trim (const char* text, const char* delimiters, bool left, bool right)
{
    size_t start = 0;
    size_t end;
    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    end = strlen (text);
    if (left)
        while (start < end && c_str_trim_char (text[start], delimiters))
            ++start;
    if (right)
        while (end > start && c_str_trim_char (text[end - 1], delimiters))
            --end;
    return c_strndup (text + start, end - start);
}

char* c_str_strip (const char* text, const char* delimiters)
{
    return c_str_trim (text, delimiters, true, true);
}

char* c_str_chug (const char* text, const char* delimiters)
{
    return c_str_trim (text, delimiters, true, false);
}

char* c_str_chomp (const char* text, const char* delimiters)
{
    return c_str_trim (text, delimiters, false, true);
}

static char* c_str_ascii_case (const char* text, bool upper)
{
    size_t index;
    char*  result;
    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    result = c_strdup (text);
    if (result == NULL)
        return NULL;
    for (index = 0; result[index] != '\0'; ++index) {
        if (upper && result[index] >= 'a' && result[index] <= 'z')
            result[index] = (char)(result[index] - 'a' + 'A');
        else if (!upper && result[index] >= 'A' && result[index] <= 'Z')
            result[index] = (char)(result[index] - 'A' + 'a');
    }
    return result;
}

char* c_str_ascii_down (const char* text)
{
    return c_str_ascii_case (text, false);
}

char* c_str_ascii_up (const char* text)
{
    return c_str_ascii_case (text, true);
}

static int c_str_digit (char value)
{
    if (value >= '0' && value <= '9')
        return value - '0';
    if (value >= 'a' && value <= 'z')
        return value - 'a' + 10;
    if (value >= 'A' && value <= 'Z')
        return value - 'A' + 10;
    return -1;
}

int c_str_parse_uint64 (const char* text, int base, uint64_t* value)
{
    const char* cursor;
    uint64_t    result = 0;
    int         digit;

    if (text == NULL || value == NULL || (base != 0 && (base < 2 || base > 36))) {
        errno = EINVAL;
        return -1;
    }
    cursor = text;
    if (*cursor == '+')
        ++cursor;
    if (base == 0) {
        base = 10;
        if (cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) {
            base = 16;
            cursor += 2;
        }
    }
    if (*cursor == '\0') {
        errno = EINVAL;
        return -1;
    }
    do {
        digit = c_str_digit (*cursor++);
        if (digit < 0 || digit >= base || result > (UINT64_MAX - (uint64_t)digit) / (uint64_t)base) {
            errno = (digit < 0 || digit >= base) ? EINVAL : ERANGE;
            return -1;
        }
        result = result * (uint64_t)base + (uint64_t)digit;
    } while (*cursor != '\0');
    *value = result;
    return 0;
}

int c_str_parse_int64 (const char* text, int base, int64_t* value)
{
    const char* cursor;
    bool        negative = false;
    uint64_t    magnitude;

    if (text == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    cursor = text;
    if (*cursor == '-' || *cursor == '+') {
        negative = *cursor == '-';
        ++cursor;
    }
    if (c_str_parse_uint64 (cursor, base, &magnitude) != 0)
        return -1;
    if (negative) {
        if (magnitude > (uint64_t)INT64_MAX + 1u) {
            errno = ERANGE;
            return -1;
        }
        *value = magnitude == (uint64_t)INT64_MAX + 1u ? INT64_MIN : -(int64_t)magnitude;
    } else {
        if (magnitude > (uint64_t)INT64_MAX) {
            errno = ERANGE;
            return -1;
        }
        *value = (int64_t)magnitude;
    }
    return 0;
}

char* c_str_escape (const char* text, bool quote)
{
    size_t index;
    size_t length;
    size_t outputSize = quote ? 2 : 0;
    size_t position = 0;
    char*  output;

    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    length = strlen (text);
    for (index = 0; index < length; ++index)
        outputSize += (text[index] == '\\' || text[index] == '"' || text[index] == '\n' || text[index] == '\r' ||
                       text[index] == '\t')
                          ? 2
                          : 1;
    output = (char*)c_malloc (outputSize + 1);
    if (output == NULL)
        return NULL;
    if (quote)
        output[position++] = '"';
    for (index = 0; index < length; ++index) {
        char value = text[index];
        if (value == '\n')
            value = 'n';
        else if (value == '\r')
            value = 'r';
        else if (value == '\t')
            value = 't';
        if (text[index] == '\n' || text[index] == '\r' || text[index] == '\t' || text[index] == '\\' ||
            text[index] == '"')
            output[position++] = '\\';
        output[position++] = value;
    }
    if (quote)
        output[position++] = '"';
    output[position] = '\0';
    return output;
}

char* c_str_join (const char* separator, const char* const* values, size_t count)
{
    size_t index;
    size_t separatorSize;
    size_t totalSize = 0;
    size_t capacity;
    char*  result;
    char*  output;

    if (separator == NULL || (values == NULL && count != 0)) {
        errno = EINVAL;
        return NULL;
    }
    separatorSize = strlen (separator);
    for (index = 0; index < count; ++index) {
        size_t valueSize;

        if (values[index] == NULL) {
            errno = EINVAL;
            return NULL;
        }
        valueSize = strlen (values[index]);
        if (c_size_add_checked (totalSize, valueSize, &totalSize) != 0) {
            return NULL;
        }
        if (index != 0 && c_size_add_checked (totalSize, separatorSize, &totalSize) != 0) {
            return NULL;
        }
    }
    if (c_size_add_checked (totalSize, 1, &capacity) != 0) {
        return NULL;
    }
    result = (char*)c_malloc (capacity);
    if (result == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    output = result;
    for (index = 0; index < count; ++index) {
        size_t valueSize = strlen (values[index]);

        if (index != 0) {
            memcpy (output, separator, separatorSize);
            output += separatorSize;
        }
        memcpy (output, values[index], valueSize);
        output += valueSize;
    }
    *output = '\0';
    return result;
}

char* c_strjoinv (const char* separator, const char* const* values)
{
    if (values == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_str_join (separator, values, c_strv_length (values));
}

char* c_strconcat (const char* first, ...)
{
    va_list     arguments;
    const char* value;
    size_t      count = 0;
    size_t      index = 0;
    const char** values;
    char*       result;

    if (first == NULL) {
        errno = EINVAL;
        return NULL;
    }
    va_start (arguments, first);
    value = first;
    while (value != NULL) {
        ++count;
        value = va_arg (arguments, const char*);
    }
    va_end (arguments);
    values = (const char**)c_calloc_array (count, sizeof (*values));
    if (values == NULL)
        return NULL;
    va_start (arguments, first);
    value = first;
    while (value != NULL) {
        values[index++] = value;
        value = va_arg (arguments, const char*);
    }
    va_end (arguments);
    result = c_str_join ("", values, count);
    c_free ((void*)values);
    return result;
}
