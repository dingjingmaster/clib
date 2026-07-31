#include <clib/quark.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

static void test_copy_and_lookup (void)
{
    char   text[] = "copied-value";
    CQuark quark = c_quark_from_string (text);

    assert (quark != C_QUARK_INVALID);
    text[0] = 'X';
    assert (strcmp (c_quark_to_string (quark), "copied-value") == 0);
    assert (c_quark_try_string ("copied-value") == quark);
    assert (c_quark_from_string ("copied-value") == quark);
}

static void test_static_and_duplicate (void)
{
    static const char staticText[] = "static-value";
    CQuark            staticQuark = c_quark_from_static_string (staticText);
    CQuark            copiedQuark = c_quark_from_string ("static-value");

    assert (staticQuark != C_QUARK_INVALID);
    assert (copiedQuark == staticQuark);
    assert (c_quark_to_string (staticQuark) == staticText);
}

static void test_empty_string (void)
{
    CQuark quark = c_quark_from_string ("");

    assert (quark != C_QUARK_INVALID);
    assert (c_quark_try_string ("") == quark);
    assert (strcmp (c_quark_to_string (quark), "") == 0);
}

static void test_try_does_not_create (void)
{
    assert (c_quark_try_string ("not-created") == C_QUARK_INVALID);
    assert (c_quark_try_string ("not-created") == C_QUARK_INVALID);
}

static void test_invalid_arguments (void)
{
    errno = 0;
    assert (c_quark_from_string (NULL) == C_QUARK_INVALID);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_quark_from_static_string (NULL) == C_QUARK_INVALID);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_quark_try_string (NULL) == C_QUARK_INVALID);
    assert (errno == EINVAL);

    assert (c_quark_to_string (C_QUARK_INVALID) == NULL);
    assert (c_quark_to_string ((CQuark)UINT32_MAX) == NULL);
}

int main (void)
{
    test_copy_and_lookup ();
    test_static_and_duplicate ();
    test_empty_string ();
    test_try_does_not_create ();
    test_invalid_arguments ();

    return 0;
}
