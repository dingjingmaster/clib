#include "error.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <stddef.h>
#include <string.h>

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
struct _CError
{
    CErrorDomain domain;
    int32_t      code;
    char*        message;
    CError*      cause;
};
/* NOLINTEND(bugprone-reserved-identifier) */

static char* c_error_copy_message (const char* message)
{
    size_t length = 0;
    size_t allocationSize = 0;
    char*  copy = NULL;

    length = strlen (message);
    if (c_size_add_checked (length, 1, &allocationSize) != 0) {
        return NULL;
    }

    copy = (char*)c_malloc (allocationSize);
    if (copy == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    memcpy (copy, message, allocationSize);
    return copy;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): matches the public error tuple order. */
static CError* c_error_new_node (CErrorDomain domain, int32_t code, const char* message)
{
    CError* error = NULL;
    char*   messageCopy = NULL;

    if (domain == C_QUARK_INVALID || message == NULL) {
        errno = EINVAL;
        return NULL;
    }

    messageCopy = c_error_copy_message (message);
    if (messageCopy == NULL) {
        return NULL;
    }

    error = (CError*)c_malloc (sizeof (CError));
    if (error == NULL) {
        c_free (messageCopy);
        errno = ENOMEM;
        return NULL;
    }

    error->domain = domain;
    error->code = code;
    error->message = messageCopy;
    error->cause = NULL;
    return error;
}

CError* c_error_new (CErrorDomain domain, int32_t code, const char* message)
{
    return c_error_new_node (domain, code, message);
}

CError* c_error_copy (const CError* error)
{
    const CError* current = error;
    CError*       copy = NULL;
    CError**      next = &copy;

    if (error == NULL) {
        errno = EINVAL;
        return NULL;
    }

    while (current != NULL) {
        CError* node = c_error_new_node (current->domain, current->code, current->message);

        if (node == NULL) {
            int savedError = errno;

            c_error_free (copy);
            errno = savedError;
            return NULL;
        }

        *next = node;
        next = &node->cause;
        current = current->cause;
    }

    return copy;
}

void c_error_free (CError* error)
{
    CError* current = error;

    while (current != NULL) {
        CError* next = current->cause;

        c_free (current->message);
        c_free (current);
        current = next;
    }
}

CErrorDomain c_error_domain (const CError* error)
{
    return error->domain;
}

int32_t c_error_code (const CError* error)
{
    return error->code;
}

const char* c_error_message (const CError* error)
{
    return error->message;
}

const CError* c_error_cause (const CError* error)
{
    return error->cause;
}

bool c_error_matches (const CError* error, CErrorDomain domain, int32_t code)
{
    return error != NULL && error->domain == domain && error->code == code;
}

int c_error_set (CError** error, CErrorDomain domain, int32_t code, const char* message)
{
    CError* newError = NULL;

    if (error == NULL) {
        return 0;
    }
    if (*error != NULL) {
        errno = EINVAL;
        return -1;
    }

    newError = c_error_new_node (domain, code, message);
    if (newError == NULL) {
        return -1;
    }

    *error = newError;
    return 0;
}

int c_error_wrap (CError** error, CErrorDomain domain, int32_t code, const char* message)
{
    CError* newError = NULL;

    if (error == NULL) {
        return 0;
    }

    newError = c_error_new_node (domain, code, message);
    if (newError == NULL) {
        return -1;
    }

    newError->cause = *error;
    *error = newError;
    return 0;
}

int c_error_propagate (CError** destination, CError* source)
{
    if (source == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (destination == NULL) {
        c_error_free (source);
        return 0;
    }
    if (*destination != NULL) {
        errno = EINVAL;
        return -1;
    }

    *destination = source;
    return 0;
}

void c_error_clear (CError** error)
{
    CError* current = NULL;

    if (error == NULL) {
        return;
    }

    current = *error;
    *error = NULL;
    c_error_free (current);
}
