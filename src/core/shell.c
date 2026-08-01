#include "shell.h"

#include <clib/memory.h>
#include <clib/string-array.h>
#include <clib/string-util.h>

#include <errno.h>
#include <string.h>

static int c_shell_append (char** buffer, size_t* size, size_t* capacity, char value)
{
    char*  resized;
    size_t nextCapacity;

    if (*size == *capacity) {
        nextCapacity = *capacity == 0 ? 32 : *capacity * 2;
        if (nextCapacity < *capacity) {
            errno = EOVERFLOW;
            return -1;
        }
        resized = c_realloc (*buffer, nextCapacity);
        if (resized == NULL) {
            return -1;
        }
        *buffer = resized;
        *capacity = nextCapacity;
    }
    (*buffer)[(*size)++] = value;
    return 0;
}

static int c_shell_finish (char** buffer, size_t size, size_t* capacity)
{
    if (c_shell_append (buffer, &size, capacity, '\0') != 0) {
        return -1;
    }
    return 0;
}

int c_shell_quote (CStringView text, char** quoted)
{
    char*  result = NULL;
    size_t size = 0;
    size_t capacity = 0;
    size_t offset;

    if ((text.data == NULL && text.size != 0) || quoted == NULL || *quoted != NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_shell_append (&result, &size, &capacity, '\'') != 0) {
        return -1;
    }
    for (offset = 0; offset < text.size; ++offset) {
        if (text.data[offset] == '\'') {
            if (c_shell_append (&result, &size, &capacity, '\'') != 0 ||
                c_shell_append (&result, &size, &capacity, '\\') != 0 ||
                c_shell_append (&result, &size, &capacity, '\'') != 0 ||
                c_shell_append (&result, &size, &capacity, '\'') != 0) {
                c_free (result);
                return -1;
            }
        } else if (c_shell_append (&result, &size, &capacity, text.data[offset]) != 0) {
            c_free (result);
            return -1;
        }
    }
    if (c_shell_append (&result, &size, &capacity, '\'') != 0 || c_shell_finish (&result, size, &capacity) != 0) {
        c_free (result);
        return -1;
    }
    *quoted = result;
    return 0;
}

static int c_shell_parse_word (CStringView text, size_t* offset, char** result)
{
    char*  buffer = NULL;
    size_t size = 0;
    size_t capacity = 0;
    char   quote = 0;
    bool   hadInput = false;

    while (*offset < text.size) {
        unsigned char value = (unsigned char)text.data[*offset];
        if (quote == 0 && (value == ' ' || value == '\t' || value == '\r' || value == '\n')) {
            break;
        }
        hadInput = true;
        if (value == '\\' && quote != '\'') {
            ++*offset;
            if (*offset >= text.size || c_shell_append (&buffer, &size, &capacity, text.data[*offset]) != 0) {
                c_free (buffer);
                errno = *offset >= text.size ? EILSEQ : errno;
                return -1;
            }
            ++*offset;
        } else if ((value == '\'' || value == '"')) {
            if (quote == 0) {
                quote = (char)value;
            } else if (quote == (char)value) {
                quote = 0;
            } else if (c_shell_append (&buffer, &size, &capacity, (char)value) != 0) {
                c_free (buffer);
                return -1;
            }
            ++*offset;
        } else if (c_shell_append (&buffer, &size, &capacity, (char)value) != 0) {
            c_free (buffer);
            return -1;
        } else {
            ++*offset;
        }
    }
    if (quote != 0 || !hadInput || c_shell_finish (&buffer, size, &capacity) != 0) {
        c_free (buffer);
        errno = quote != 0 || !hadInput ? EILSEQ : errno;
        return -1;
    }
    *result = buffer;
    return 0;
}

int c_shell_unquote (CStringView text, char** unquoted)
{
    size_t offset = 0;
    char*  result = NULL;

    if ((text.data == NULL && text.size != 0) || unquoted == NULL || *unquoted != NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_shell_parse_word (text, &offset, &result) != 0 || offset != text.size) {
        c_free (result);
        errno = EILSEQ;
        return -1;
    }
    *unquoted = result;
    return 0;
}

int c_shell_parse_argv (CStringView command, char*** argv, size_t* argc)
{
    CStringArray* array;
    char*         word;
    size_t        offset = 0;
    size_t        count;

    if ((command.data == NULL && command.size != 0) || argv == NULL || argc == NULL || *argv != NULL) {
        errno = EINVAL;
        return -1;
    }
    array = c_string_array_new ();
    if (array == NULL) {
        return -1;
    }
    while (offset < command.size) {
        while (offset < command.size && (command.data[offset] == ' ' || command.data[offset] == '\t' ||
                                         command.data[offset] == '\r' || command.data[offset] == '\n')) {
            ++offset;
        }
        if (offset == command.size) {
            break;
        }
        word = NULL;
        if (c_shell_parse_word (command, &offset, &word) != 0 || c_string_array_append_take (array, word) != 0) {
            c_free (word);
            c_string_array_free (array);
            return -1;
        }
    }
    count = c_string_array_size (array);
    if (count == 0) {
        c_string_array_free (array);
        errno = EINVAL;
        return -1;
    }
    if (c_string_array_to_strv (array, argv, argc) != 0) {
        c_string_array_free (array);
        return -1;
    }
    return 0;
}
