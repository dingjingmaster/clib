#include <clib/error.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

static CErrorDomain test_error_domain (void)
{
    static const char domainText[] = "clib-test-error";

    return c_quark_from_static_string (domainText);
}

static void test_new_copies_message (void)
{
    char    message[] = "original message";
    CError* error = c_error_new (test_error_domain (), 17, message);

    assert (error != NULL);
    message[0] = 'X';
    assert (c_error_domain (error) == test_error_domain ());
    assert (c_error_code (error) == 17);
    assert (strcmp (c_error_message (error), "original message") == 0);
    assert (c_error_cause (error) == NULL);
    assert (c_error_matches (error, test_error_domain (), 17));
    assert (!c_error_matches (error, test_error_domain (), 18));
    assert (!c_error_matches (NULL, test_error_domain (), 17));

    c_error_free (error);
}

static void test_copy_preserves_cause_chain (void)
{
    CError*       error = NULL;
    CError*       copy = NULL;
    const CError* cause = NULL;

    assert (c_error_set (&error, test_error_domain (), 1, "root") == 0);
    assert (c_error_wrap (&error, test_error_domain (), 2, "middle") == 0);
    assert (c_error_wrap (&error, test_error_domain (), 3, "top") == 0);

    copy = c_error_copy (error);
    assert (copy != NULL);
    assert (copy != error);
    assert (c_error_code (copy) == 3);
    assert (strcmp (c_error_message (copy), "top") == 0);

    cause = c_error_cause (copy);
    assert (cause != NULL);
    assert (cause != c_error_cause (error));
    assert (c_error_code (cause) == 2);
    assert (strcmp (c_error_message (cause), "middle") == 0);

    cause = c_error_cause (cause);
    assert (cause != NULL);
    assert (c_error_code (cause) == 1);
    assert (strcmp (c_error_message (cause), "root") == 0);
    assert (c_error_cause (cause) == NULL);

    c_error_free (copy);
    assert (c_error_code (error) == 3);
    c_error_free (error);
}

static void test_set_and_wrap_failure_are_atomic (void)
{
    CError* error = NULL;
    CError* original = NULL;

    assert (c_error_set (NULL, test_error_domain (), 1, "ignored") == 0);
    assert (c_error_wrap (NULL, test_error_domain (), 1, "ignored") == 0);

    assert (c_error_set (&error, test_error_domain (), 1, "root") == 0);
    original = error;

    errno = 0;
    assert (c_error_set (&error, test_error_domain (), 2, "duplicate") == -1);
    assert (errno == EINVAL);
    assert (error == original);

    errno = 0;
    assert (c_error_wrap (&error, C_QUARK_INVALID, 2, "invalid") == -1);
    assert (errno == EINVAL);
    assert (error == original);
    assert (c_error_cause (error) == NULL);

    c_error_clear (&error);
    assert (error == NULL);
    c_error_clear (&error);
    c_error_clear (NULL);
}

static void test_propagate_ownership (void)
{
    CError* destination = NULL;
    CError* source = c_error_new (test_error_domain (), 1, "source");
    CError* occupied = c_error_new (test_error_domain (), 2, "occupied");
    CError* rejected = c_error_new (test_error_domain (), 3, "rejected");

    assert (source != NULL);
    assert (occupied != NULL);
    assert (rejected != NULL);

    assert (c_error_propagate (&destination, source) == 0);
    assert (destination == source);

    errno = 0;
    assert (c_error_propagate (&destination, rejected) == -1);
    assert (errno == EINVAL);
    assert (destination == source);
    assert (c_error_code (rejected) == 3);

    assert (c_error_propagate (NULL, occupied) == 0);

    errno = 0;
    assert (c_error_propagate (&destination, NULL) == -1);
    assert (errno == EINVAL);
    assert (destination == source);

    c_error_free (rejected);
    c_error_free (destination);
}

static void test_invalid_constructor_arguments (void)
{
    errno = 0;
    assert (c_error_new (C_QUARK_INVALID, 1, "message") == NULL);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_error_new (test_error_domain (), 1, NULL) == NULL);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_error_copy (NULL) == NULL);
    assert (errno == EINVAL);
}

static void test_deep_chain_is_iterative (void)
{
    enum
    {
        ERROR_DEPTH = 4096
    };

    CError*  error = NULL;
    CError*  copy = NULL;
    uint32_t index = 0;

    assert (c_error_set (&error, test_error_domain (), 0, "root") == 0);
    for (index = 1; index < ERROR_DEPTH; ++index) {
        assert (c_error_wrap (&error, test_error_domain (), (int32_t)index, "wrapped") == 0);
    }

    copy = c_error_copy (error);
    assert (copy != NULL);
    assert (c_error_code (copy) == ERROR_DEPTH - 1);

    c_error_free (copy);
    c_error_free (error);
}

int main (void)
{
    test_new_copies_message ();
    test_copy_preserves_cause_chain ();
    test_set_and_wrap_failure_are_atomic ();
    test_propagate_ownership ();
    test_invalid_constructor_arguments ();
    test_deep_chain_is_iterative ();

    c_error_free (NULL);
    return 0;
}
