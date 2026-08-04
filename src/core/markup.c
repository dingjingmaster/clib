#include "markup.h"

#include <clib/memory.h>
#include <clib/utf8.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

static bool c_markup_name_first (unsigned char value)
{
    return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') || value == '_' || value == ':';
}

static bool c_markup_name_nth (unsigned char value)
{
    return c_markup_name_first (value) || (value >= '0' && value <= '9') || value == '-' || value == '.';
}

static void c_markup_skip_space (CStringView input, size_t* offset)
{
    while (*offset < input.size && (input.data[*offset] == ' ' || input.data[*offset] == '\t' ||
                                    input.data[*offset] == '\r' || input.data[*offset] == '\n')) {
        ++*offset;
    }
}

static int c_markup_fail (size_t* errorOffset, size_t offset, int error)
{
    if (errorOffset != NULL) {
        *errorOffset = offset;
    }
    errno = error == C_MARKUP_ERROR_INVALID_UTF8 ? EILSEQ : EINVAL;
    return -1;
}

static bool c_markup_equal (CStringView left, CStringView right)
{
    return left.size == right.size && memcmp (left.data, right.data, left.size) == 0;
}

struct _CMarkupContext
{
    CMarkupParser parser;
    void*         userData;
    char*         data;
    size_t        size;
    size_t        capacity;
    bool          ended;
};

int c_markup_parse (CStringView input, const CMarkupParser* parser, void* userData, size_t* errorOffset)
{
    CStringView* stack = NULL;
    CStringView* names = NULL;
    CStringView* values = NULL;
    size_t       stackSize = 0;
    size_t       stackCapacity = 0;
    size_t       attributeCount;
    size_t       attributeCapacity;
    size_t       offset = 0;
    size_t       textStart = 0;
    size_t       start;
    size_t       nameEnd;
    size_t       elementStart;
    CStringView  elementName;
    size_t       end;
    size_t       nextCapacity;
    char         quote;
    bool         seenRoot = false;
    int          result = -1;

    if ((input.data == NULL && input.size != 0) || parser == NULL || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (input, errorOffset) != 0) {
        errno = EILSEQ;
        return -1;
    }
    while (offset < input.size) {
        if (input.data[offset] != '<') {
            ++offset;
            continue;
        }
        if (offset > textStart && parser->text != NULL) {
            parser->text ((CStringView){input.data + textStart, offset - textStart}, userData);
        }
        start = offset;
        if (offset + 4 <= input.size && memcmp (input.data + offset, "<!--", 4) == 0) {
            end = offset + 4;
            while (end + 2 < input.size && memcmp (input.data + end, "-->", 3) != 0) {
                ++end;
            }
            if (end + 2 >= input.size) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            end += 3;
            if (parser->passthrough != NULL) {
                parser->passthrough ((CStringView){input.data + start, end - start}, userData);
            }
            offset = end;
            textStart = offset;
            continue;
        }
        if (offset + 9 <= input.size && memcmp (input.data + offset, "<![CDATA[", 9) == 0) {
            end = offset + 9;
            while (end + 2 < input.size && memcmp (input.data + end, "]]>", 3) != 0) {
                ++end;
            }
            if (end + 2 >= input.size) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            end += 3;
            if (parser->passthrough != NULL) {
                parser->passthrough ((CStringView){input.data + start, end - start}, userData);
            }
            offset = end;
            textStart = offset;
            continue;
        }
        if (offset + 2 < input.size && input.data[offset + 1] == '?') {
            end = offset + 2;
            while (end + 1 < input.size && !(input.data[end] == '?' && input.data[end + 1] == '>')) {
                ++end;
            }
            if (end + 1 >= input.size) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            end += 2;
            if (parser->passthrough != NULL) {
                parser->passthrough ((CStringView){input.data + start, end - start}, userData);
            }
            offset = end;
            textStart = offset;
            continue;
        }
        ++offset;
        if (offset < input.size && input.data[offset] == '/') {
            ++offset;
            start = offset;
            if (offset >= input.size || !c_markup_name_first ((unsigned char)input.data[offset])) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            while (offset < input.size && c_markup_name_nth ((unsigned char)input.data[offset])) {
                ++offset;
            }
            if (stackSize == 0 ||
                !c_markup_equal (stack[stackSize - 1], (CStringView){input.data + start, offset - start})) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_MISMATCHED_ELEMENT);
                goto done;
            }
            c_markup_skip_space (input, &offset);
            if (offset >= input.size || input.data[offset] != '>') {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            if (parser->endElement != NULL) {
                parser->endElement (stack[stackSize - 1], userData);
            }
            --stackSize;
            ++offset;
            textStart = offset;
            continue;
        }
        elementStart = offset;
        if (offset >= input.size || !c_markup_name_first ((unsigned char)input.data[offset])) {
            result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
            goto done;
        }
        while (offset < input.size && c_markup_name_nth ((unsigned char)input.data[offset])) {
            ++offset;
        }
        elementName = (CStringView){input.data + elementStart, offset - elementStart};
        if (stackSize == 0) {
            if (seenRoot) {
                result = c_markup_fail (errorOffset, start, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            seenRoot = true;
        }
        attributeCount = 0;
        attributeCapacity = 0;
        for (;;) {
            c_markup_skip_space (input, &offset);
            if (offset >= input.size) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            if (input.data[offset] == '>') {
                ++offset;
                break;
            }
            if (input.data[offset] == '/' && offset + 1 < input.size && input.data[offset + 1] == '>') {
                offset += 2;
                break;
            }
            start = offset;
            if (!c_markup_name_first ((unsigned char)input.data[offset])) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            while (offset < input.size && c_markup_name_nth ((unsigned char)input.data[offset])) {
                ++offset;
            }
            nameEnd = offset;
            c_markup_skip_space (input, &offset);
            if (offset >= input.size || input.data[offset] != '=') {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            ++offset;
            c_markup_skip_space (input, &offset);
            if (offset >= input.size || (input.data[offset] != '\'' && input.data[offset] != '"')) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_PARSE);
                goto done;
            }
            quote = input.data[offset++];
            end = offset;
            while (end < input.size && input.data[end] != quote) {
                if (input.data[end] == '<') {
                    result = c_markup_fail (errorOffset, end, C_MARKUP_ERROR_PARSE);
                    goto done;
                }
                ++end;
            }
            if (end >= input.size) {
                result = c_markup_fail (errorOffset, offset, C_MARKUP_ERROR_UNEXPECTED_EOF);
                goto done;
            }
            if (attributeCount == attributeCapacity) {
                nextCapacity = attributeCapacity == 0 ? 4 : attributeCapacity * 2;
                names = c_realloc (names, nextCapacity * sizeof (*names));
                values = c_realloc (values, nextCapacity * sizeof (*values));
                if (names == NULL || values == NULL) {
                    result = -1;
                    goto done;
                }
                attributeCapacity = nextCapacity;
            }
            names[attributeCount] = (CStringView){input.data + start, nameEnd - start};
            values[attributeCount++] = (CStringView){input.data + offset, end - offset};
            offset = end + 1;
        }
        if (stackSize == stackCapacity) {
            nextCapacity = stackCapacity == 0 ? 8 : stackCapacity * 2;
            stack = c_realloc (stack, nextCapacity * sizeof (*stack));
            if (stack == NULL) {
                result = -1;
                goto done;
            }
            stackCapacity = nextCapacity;
        }
        stack[stackSize++] = elementName;
        if (parser->startElement != NULL) {
            parser->startElement (stack[stackSize - 1], names, values, attributeCount, userData);
        }
        if (input.data[offset - 2] == '/' && input.data[offset - 1] == '>') {
            if (parser->endElement != NULL) {
                parser->endElement (stack[stackSize - 1], userData);
            }
            --stackSize;
        }
        textStart = offset;
    }
    if (textStart < input.size && parser->text != NULL) {
        parser->text ((CStringView){input.data + textStart, input.size - textStart}, userData);
    }
    if (!seenRoot || stackSize != 0) {
        result = c_markup_fail (errorOffset, input.size, C_MARKUP_ERROR_UNEXPECTED_EOF);
        goto done;
    }
    *errorOffset = input.size;
    result = 0;
done:
    c_free (stack);
    c_free (names);
    c_free (values);
    return result;
}

CMarkupContext* c_markup_context_new (const CMarkupParser* parser, void* userData)
{
    CMarkupContext* context;

    if (parser == NULL) {
        errno = EINVAL;
        return NULL;
    }
    context = c_malloc0 (sizeof (*context));
    if (context == NULL) {
        return NULL;
    }
    context->parser = *parser;
    context->userData = userData;
    return context;
}

int c_markup_context_parse (CMarkupContext* context, CStringView chunk)
{
    size_t required;
    size_t capacity;
    char*  data;

    if (context == NULL || (chunk.data == NULL && chunk.size != 0) || context->ended) {
        errno = EINVAL;
        return -1;
    }
    if (chunk.size > SIZE_MAX - context->size - 1) {
        errno = EOVERFLOW;
        return -1;
    }
    required = context->size + chunk.size + 1;
    if (required > context->capacity) {
        capacity = context->capacity == 0 ? 64 : context->capacity;
        while (capacity < required) {
            if (capacity > SIZE_MAX / 2) {
                capacity = required;
                break;
            }
            capacity *= 2;
        }
        data = c_realloc (context->data, capacity);
        if (data == NULL) {
            return -1;
        }
        context->data = data;
        context->capacity = capacity;
    }
    if (chunk.size != 0) {
        memcpy (context->data + context->size, chunk.data, chunk.size);
        context->size += chunk.size;
    }
    context->data[context->size] = '\0';
    return 0;
}

int c_markup_context_end_parse (CMarkupContext* context, size_t* errorOffset)
{
    int result;

    if (context == NULL || errorOffset == NULL || context->ended) {
        errno = EINVAL;
        return -1;
    }
    context->ended = true;
    result = c_markup_parse (c_string_view_from_data (context->data, context->size), &context->parser,
                             context->userData, errorOffset);
    return result;
}

void c_markup_context_free (CMarkupContext* context)
{
    if (context != NULL) {
        c_free (context->data);
        c_free (context);
    }
}

int c_markup_escape_text (CStringView text, char* buffer, size_t capacity, size_t* required)
{
    static const char* replacements[] = {"&amp;", "&lt;", "&gt;", "&quot;", "&apos;"};
    size_t             needed = 0;
    size_t             offset;
    size_t             length;
    const char*        replacement;

    if ((text.data == NULL && text.size != 0) || required == NULL || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    for (offset = 0; offset < text.size; ++offset) {
        switch (text.data[offset]) {
        case '&':
            replacement = replacements[0];
            break;
        case '<':
            replacement = replacements[1];
            break;
        case '>':
            replacement = replacements[2];
            break;
        case '"':
            replacement = replacements[3];
            break;
        case '\'':
            replacement = replacements[4];
            break;
        default:
            replacement = NULL;
            break;
        }
        length = replacement == NULL ? 1 : strlen (replacement);
        if (needed > SIZE_MAX - length) {
            errno = EOVERFLOW;
            return -1;
        }
        needed += length;
    }
    *required = needed;
    if (capacity < needed) {
        errno = ERANGE;
        return -1;
    }
    needed = 0;
    for (offset = 0; offset < text.size; ++offset) {
        switch (text.data[offset]) {
        case '&':
            replacement = replacements[0];
            break;
        case '<':
            replacement = replacements[1];
            break;
        case '>':
            replacement = replacements[2];
            break;
        case '"':
            replacement = replacements[3];
            break;
        case '\'':
            replacement = replacements[4];
            break;
        default:
            replacement = NULL;
            break;
        }
        if (replacement == NULL) {
            buffer[needed++] = text.data[offset];
        } else {
            length = strlen (replacement);
            memcpy (buffer + needed, replacement, length);
            needed += length;
        }
    }
    return 0;
}

static int c_markup_entity (CStringView text, size_t offset, uint32_t* value, size_t* consumed)
{
    size_t       end = offset + 1;
    size_t       index;
    uint64_t     number = 0;
    unsigned int base = 10;
    if (end >= text.size || text.data[offset] != '&') {
        errno = EINVAL;
        return -1;
    }
    while (end < text.size && text.data[end] != ';')
        ++end;
    if (end == text.size) {
        errno = EINVAL;
        return -1;
    }
    if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&amp;")))
        *value = '&';
    else if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&lt;")))
        *value = '<';
    else if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&gt;")))
        *value = '>';
    else if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&quot;")))
        *value = '"';
    else if (c_markup_equal ((CStringView){text.data + offset, end - offset + 1}, c_string_view_from_cstr ("&apos;")))
        *value = '\'';
    else {
        index = offset + 1;
        if (index >= end || text.data[index++] != '#') {
            errno = EINVAL;
            return -1;
        }
        if (index < end && (text.data[index] == 'x' || text.data[index] == 'X')) {
            base = 16;
            ++index;
        }
        if (index == end) {
            errno = EINVAL;
            return -1;
        }
        for (; index < end; ++index) {
            unsigned int digit;
            if (text.data[index] >= '0' && text.data[index] <= '9')
                digit = (unsigned int)(text.data[index] - '0');
            else if (base == 16 && text.data[index] >= 'a' && text.data[index] <= 'f')
                digit = (unsigned int)(text.data[index] - 'a' + 10);
            else if (base == 16 && text.data[index] >= 'A' && text.data[index] <= 'F')
                digit = (unsigned int)(text.data[index] - 'A' + 10);
            else {
                errno = EINVAL;
                return -1;
            }
            if (number > (UINT32_MAX - digit) / base) {
                errno = ERANGE;
                return -1;
            }
            number = number * base + digit;
        }
        if (number == 0 || number > 0x10FFFF || (number >= 0xD800 && number <= 0xDFFF)) {
            errno = EINVAL;
            return -1;
        }
        *value = (uint32_t)number;
    }
    *consumed = end - offset + 1;
    return 0;
}

int c_markup_unescape_text (CStringView text, char* buffer, size_t capacity, size_t* required)
{
    size_t offset;
    size_t needed = 0;
    if ((text.data == NULL && text.size != 0) || required == NULL || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_validate_with_error (text, &offset) != 0)
        return -1;
    for (offset = 0; offset < text.size;) {
        uint32_t value;
        size_t   consumed;
        size_t   bytes;
        if (text.data[offset] == '&') {
            if (c_markup_entity (text, offset, &value, &consumed) != 0)
                return -1;
        } else if (c_utf8_next (text, offset, &consumed, &value) != 0) {
            return -1;
        }
        bytes = value < 0x80 ? 1 : value <= 0x7FF ? 2 : value <= 0xFFFF ? 3 : 4;
        if (needed > SIZE_MAX - bytes) {
            errno = EOVERFLOW;
            return -1;
        }
        needed += bytes;
        offset += consumed;
    }
    *required = needed;
    if (capacity < needed) {
        errno = ERANGE;
        return -1;
    }
    if (buffer == NULL)
        return 0;
    offset = 0;
    needed = 0;
    while (offset < text.size) {
        uint32_t value;
        size_t   consumed;
        if (text.data[offset] == '&') {
            if (c_markup_entity (text, offset, &value, &consumed) != 0)
                return -1;
        } else if (c_utf8_next (text, offset, &consumed, &value) != 0) {
            return -1;
        }
        if (value < 0x80)
            buffer[needed++] = (char)value;
        else if (value <= 0x7FF) {
            buffer[needed++] = (char)(0xC0 | (value >> 6));
            buffer[needed++] = (char)(0x80 | (value & 0x3F));
        } else if (value <= 0xFFFF) {
            buffer[needed++] = (char)(0xE0 | (value >> 12));
            buffer[needed++] = (char)(0x80 | ((value >> 6) & 0x3F));
            buffer[needed++] = (char)(0x80 | (value & 0x3F));
        } else {
            buffer[needed++] = (char)(0xF0 | (value >> 18));
            buffer[needed++] = (char)(0x80 | ((value >> 12) & 0x3F));
            buffer[needed++] = (char)(0x80 | ((value >> 6) & 0x3F));
            buffer[needed++] = (char)(0x80 | (value & 0x3F));
        }
        offset += consumed;
    }
    return 0;
}
