#include "string-view.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

static bool c_string_view_valid (CStringView view)
{
    return view.data != NULL || view.size == 0;
}

CStringView c_string_view_from_cstr (const char* text)
{
    CStringView view = {NULL, 0};

    if (text == NULL) {
        errno = EINVAL;
        return view;
    }
    view.data = text;
    view.size = strlen (text);
    return view;
}

CStringView c_string_view_from_data (const char* data, size_t size)
{
    CStringView view = {data, size};

    if (data == NULL && size != 0) {
        view.size = 0;
        errno = EINVAL;
    }
    return view;
}

int c_string_view_subview (CStringView view, size_t offset, size_t size, CStringView* result)
{
    CStringView subview;

    if (!c_string_view_valid (view) || result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset > view.size || size > view.size - offset) {
        errno = ERANGE;
        return -1;
    }
    subview.data = view.data == NULL ? NULL : view.data + offset;
    subview.size = size;
    *result = subview;
    return 0;
}

int c_string_view_compare (CStringView left, CStringView right)
{
    size_t commonSize;
    int    result;

    if (!c_string_view_valid (left) || !c_string_view_valid (right)) {
        errno = EINVAL;
        return 0;
    }
    commonSize = left.size < right.size ? left.size : right.size;
    result = commonSize == 0 ? 0 : memcmp (left.data, right.data, commonSize);
    if (result != 0) {
        return result;
    }
    return (left.size > right.size) - (left.size < right.size);
}

bool c_string_view_equal (CStringView left, CStringView right)
{
    if (!c_string_view_valid (left) || !c_string_view_valid (right)) {
        errno = EINVAL;
        return false;
    }
    return left.size == right.size && (left.size == 0 || memcmp (left.data, right.data, left.size) == 0);
}

size_t c_string_view_find (CStringView view, CStringView needle, size_t offset)
{
    size_t index;

    if (!c_string_view_valid (view) || !c_string_view_valid (needle)) {
        errno = EINVAL;
        return SIZE_MAX;
    }
    if (offset > view.size) {
        errno = ERANGE;
        return SIZE_MAX;
    }
    if (needle.size == 0) {
        return offset;
    }
    if (needle.size > view.size - offset) {
        return SIZE_MAX;
    }
    for (index = offset; index <= view.size - needle.size; ++index) {
        if (memcmp (view.data + index, needle.data, needle.size) == 0) {
            return index;
        }
    }
    return SIZE_MAX;
}

size_t c_string_view_rfind (CStringView view, CStringView needle)
{
    size_t index;

    if (!c_string_view_valid (view) || !c_string_view_valid (needle)) {
        errno = EINVAL;
        return SIZE_MAX;
    }
    if (needle.size == 0) {
        return view.size;
    }
    if (needle.size > view.size) {
        return SIZE_MAX;
    }
    index = view.size - needle.size;
    for (;;) {
        if (memcmp (view.data + index, needle.data, needle.size) == 0) {
            return index;
        }
        if (index == 0) {
            break;
        }
        --index;
    }
    return SIZE_MAX;
}

bool c_string_view_starts_with (CStringView view, CStringView prefix)
{
    if (!c_string_view_valid (view) || !c_string_view_valid (prefix)) {
        errno = EINVAL;
        return false;
    }
    return prefix.size <= view.size && (prefix.size == 0 || memcmp (view.data, prefix.data, prefix.size) == 0);
}

bool c_string_view_ends_with (CStringView view, CStringView suffix)
{
    if (!c_string_view_valid (view) || !c_string_view_valid (suffix)) {
        errno = EINVAL;
        return false;
    }
    return suffix.size <= view.size &&
           (suffix.size == 0 || memcmp (view.data + view.size - suffix.size, suffix.data, suffix.size) == 0);
}

static bool c_ascii_is_space (char value)
{
    return value == ' ' || (value >= '\t' && value <= '\r');
}

CStringView c_string_view_trim_ascii (CStringView view)
{
    size_t begin = 0;
    size_t end = view.size;

    if (!c_string_view_valid (view)) {
        CStringView empty = {NULL, 0};
        errno = EINVAL;
        return empty;
    }
    while (begin < end && c_ascii_is_space (view.data[begin])) {
        ++begin;
    }
    while (end > begin && c_ascii_is_space (view.data[end - 1])) {
        --end;
    }
    view.data = view.data == NULL ? NULL : view.data + begin;
    view.size = end - begin;
    return view;
}

char* c_string_view_to_cstr (CStringView view)
{
    size_t capacity;
    char*  copy;

    if (!c_string_view_valid (view)) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_add_checked (view.size, 1, &capacity) != 0) {
        return NULL;
    }
    copy = (char*)c_malloc (capacity);
    if (copy == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    if (view.size != 0) {
        memcpy (copy, view.data, view.size);
    }
    copy[view.size] = '\0';
    return copy;
}
