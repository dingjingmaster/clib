#include <clib/test.h>
#include <clib/string-view.h>

#include <assert.h>
#include <string.h>

static int pass (void* data)
{
    return data != NULL ? 0 : 1;
}

static int fail (void* data)
{
    (void)data;
    return 1;
}

static CTestResult skip (void* data)
{
    (void)data;
    return C_TEST_RESULT_SKIP;
}

static CTestResult incomplete (void* data)
{
    (void)data;
    return C_TEST_RESULT_INCOMPLETE;
}

int main (void)
{
    CTestRunner* runner = c_test_runner_new ();
    size_t       passed;
    size_t       failed;
    size_t       skipped;
    size_t       incompleteCount;
    const char*  text;

    assert (runner != NULL);
    assert (c_test_runner_message (runner, "boot") == 0);
    assert (c_test_runner_summary (runner, "runner metadata") == 0);
    assert (c_test_runner_bug_base (runner, "https://bugs.example/") == 0);
    assert (c_test_runner_bug (runner, "123") == 0);
    assert (c_test_runner_message_count (runner) == 1);
    assert (c_test_runner_get_message (runner, 0, &text) == 0 && text != NULL && strcmp (text, "boot") == 0);
    assert (c_test_runner_summary_count (runner) == 1);
    assert (c_test_runner_get_summary (runner, 0, &text) == 0 && text != NULL && strcmp (text, "runner metadata") == 0);
    assert (c_test_runner_bug_count (runner) == 1);
    assert (c_test_runner_get_bug (runner, 0, &text) == 0 && text != NULL &&
            strcmp (text, "https://bugs.example/123") == 0);
    assert (c_test_runner_add (runner, "pass", pass, runner) == 0);
    assert (c_test_runner_add (runner, "fail", fail, NULL) == 0);
    assert (c_test_runner_size (runner) == 2);
    assert (c_test_runner_run (runner, &passed, &failed) == -1 && passed == 1 && failed == 1);
    assert (c_test_runner_set_filter (runner, c_string_view_from_cstr ("pass")) == 0);
    assert (c_test_runner_run (runner, &passed, &failed) == 0 && passed == 1 && failed == 0);
    assert (c_test_runner_add_result (runner, "skip", skip, NULL) == 0);
    assert (c_test_runner_add_result (runner, "incomplete", incomplete, NULL) == 0);
    assert (c_test_runner_set_filter (runner, (CStringView){NULL, 0}) == 0);
    assert (c_test_runner_run_full (runner, &passed, &failed, &skipped, &incompleteCount) == -1 && passed == 1 &&
            failed == 1 && skipped == 1 && incompleteCount == 1);
    c_test_runner_free (runner);
    return 0;
}
