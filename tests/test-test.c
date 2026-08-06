#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX nanosleep declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include <clib/memory.h>
#include <clib/string-util.h>
#include <clib/string-view.h>
#include <clib/test.h>

#include <assert.h>
#include <stdint.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <time.h>
#endif

static int queueDestroyLog[4];
static int queueDestroyCount;
static int fixtureEvents[6];
static int fixtureEventCount;

typedef struct
{
    int value;
} Fixture;

static void record_destroy (void* data)
{
    queueDestroyLog[queueDestroyCount++] = *(int*)data;
}

static void wait_for_timer_tick (void)
{
#if defined(_WIN32)
    Sleep (1);
#else
    struct timespec delay;

    delay.tv_sec = 0;
    delay.tv_nsec = 1000000;
    (void)nanosleep (&delay, NULL);
#endif
}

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

static int global_func_count;
static int global_data_count;

static void global_func (void)
{
    ++global_func_count;
}

static void global_data_func (const void* data)
{
    global_data_count += *(const int*)data;
}

static void global_fail_func (void)
{
    c_test_fail ();
}

static void fixture_setup (void* fixture, const void* data)
{
    Fixture* fixtureData = (Fixture*)fixture;

    fixtureData->value = *(const int*)data;
    fixtureEvents[fixtureEventCount++] = fixtureData->value;
}

static void fixture_test (void* fixture, const void* data)
{
    Fixture* fixtureData = (Fixture*)fixture;

    assert (fixtureData->value == *(const int*)data);
    fixtureEvents[fixtureEventCount++] = fixtureData->value + 1;
}

static void fixture_teardown (void* fixture, const void* data)
{
    Fixture* fixtureData = (Fixture*)fixture;

    assert (fixtureData->value == *(const int*)data);
    fixtureEvents[fixtureEventCount++] = fixtureData->value + 2;
}

int main (void)
{
    CTestRunner*        runner = c_test_runner_new ();
    size_t              passed;
    size_t              failed;
    size_t              skipped;
    size_t              incompleteCount;
    const char*         text;
    CTestPerfResultKind perfKind;
    double              perfQuantity;
    int                 first = 1;
    int                 second = 2;
    char*               queuedString;
    int32_t             randomInt;
    double              randomDouble;
    CTestSuite*         suite;
    CTestSuite*         childSuite;
    CTestCase*          fixtureCase;
    int                 fixtureSeed = 7;
#if defined(_WIN32)
    const char*         trapPassArgs[] = {"cmd", "/C", "exit 0", NULL};
    const char*         trapFailArgs[] = {"cmd", "/C", "exit 3", NULL};
    const char*         trapExecutable = "cmd";
#else
    const char*         trapPassArgs[] = {"sh", "-c", "exit 0", NULL};
    const char*         trapFailArgs[] = {"sh", "-c", "exit 3", NULL};
    const char*         trapExecutable = "sh";
#endif
    CTestTrapResult     trapResult;
    CTestTrapResult     trapOutputResult;
    const char*         trapStdout;
    const char*         trapStderr;
    const char*         expectedDomain;
    const char*         expectedPattern;
    int                 expectedLevel;
    int                 globalData = 5;
    const char*         trapEnvp[] = {"CLIB_TRAP_ENV=trap-env", NULL};
#if defined(_WIN32)
    const char*         trapOutputArgs[] = {"cmd", "/C", "echo trap-out&&echo trap-err 1>&2", NULL};
    const char*         trapEnvExecutable = trapExecutable;
    const char*         trapEnvArgs[] = {"cmd", "/C", "echo %CLIB_TRAP_ENV%", NULL};
#else
    const char*         trapOutputArgs[] = {"sh", "-c", "printf trap-out; printf trap-err >&2", NULL};
    const char*         trapEnvExecutable = "/bin/sh";
    const char*         trapEnvArgs[] = {"sh", "-c", "printf %s \"$CLIB_TRAP_ENV\"", NULL};
#endif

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
    assert (c_test_timer_last () == 0.0);
    assert (c_test_timer_start () == 0);
    assert (c_test_timer_last () == 0.0);
    wait_for_timer_tick ();
    assert (c_test_timer_elapsed () > 0.0);
    assert (c_test_timer_last () > 0.0);
    assert (c_test_perf_result_clear () == 0);
    assert (c_test_minimized_result (0.25, "timer-test-time") == 0);
    assert (c_test_maximized_result (5.0, "bogus-quantity") == 0);
    assert (c_test_perf_result_count () == 2);
    assert (c_test_perf_result_get (0, &perfKind, &perfQuantity, &text) == 0 && perfKind == C_TEST_PERF_MINIMIZED &&
            perfQuantity == 0.25 && text != NULL && strcmp (text, "timer-test-time") == 0);
    assert (c_test_perf_result_get (1, &perfKind, &perfQuantity, &text) == 0 && perfKind == C_TEST_PERF_MAXIMIZED &&
            perfQuantity == 5.0 && text != NULL && strcmp (text, "bogus-quantity") == 0);
    assert (c_test_perf_result_clear () == 0);
    assert (c_test_perf_result_count () == 0);
    queuedString = c_strdup ("queued");
    assert (queuedString != NULL);
    assert (c_test_queue_destroy (record_destroy, &first) == 0);
    assert (c_test_queue_destroy (record_destroy, &second) == 0);
    assert (c_test_queue_free (queuedString) == 0);
    assert (c_test_queue_count () == 3);
    assert (c_test_queue_run () == 0);
    assert (queueDestroyCount == 2);
    assert (queueDestroyLog[0] == 2);
    assert (queueDestroyLog[1] == 1);
    assert (c_test_queue_count () == 0);
    assert (c_test_rand_int (&randomInt) == 0);
    assert (c_test_rand_int_range (-7, 11, &randomInt) == 0 && randomInt >= -7 && randomInt < 11);
    assert (c_test_rand_double (&randomDouble) == 0 && randomDouble >= 0.0 && randomDouble < 1.0);
    assert (c_test_rand_double_range (-3.5, 2.25, &randomDouble) == 0 && randomDouble >= -3.5 && randomDouble < 2.25);
    assert (c_test_trap_subprocess (trapExecutable, trapPassArgs, 3, 5000, &trapResult) == 0);
    assert (c_test_trap_has_passed (&trapResult));
    assert (!c_test_trap_has_failed (&trapResult));
    assert (c_test_trap_subprocess (trapExecutable, trapFailArgs, 3, 5000, &trapResult) == 0);
    assert (!c_test_trap_has_passed (&trapResult));
    assert (c_test_trap_has_failed (&trapResult));
    assert (c_test_trap_subprocess_full (trapExecutable, trapOutputArgs, 3, 5000, &trapOutputResult) == 0);
    assert (c_test_trap_get_stdout (&trapOutputResult, &trapStdout) == 0);
    assert (c_test_trap_get_stderr (&trapOutputResult, &trapStderr) == 0);
    assert (trapStdout != NULL && strstr (trapStdout, "trap-out") != NULL);
    assert (trapStderr != NULL && strstr (trapStderr, "trap-err") != NULL);
    assert (c_test_trap_stdout_contains (&trapOutputResult, "trap-out"));
    assert (c_test_trap_stderr_contains (&trapOutputResult, "trap-err"));
    assert (c_test_trap_assert_passed (&trapOutputResult) == 0);
    assert (c_test_trap_assert_stdout (&trapOutputResult, "trap-out") == 0);
    assert (c_test_trap_assert_stderr (&trapOutputResult, "trap-err") == 0);
    assert (c_test_trap_assert_failed (&trapOutputResult) == -1);
    c_test_trap_result_clear (&trapOutputResult);
    assert (c_test_trap_subprocess_full_envp (trapEnvExecutable, trapEnvArgs, 3, trapEnvp, 5000, &trapOutputResult) == 0);
    assert (c_test_trap_assert_passed (&trapOutputResult) == 0);
    assert (c_test_trap_assert_stdout (&trapOutputResult, "trap-env") == 0);
    c_test_trap_result_clear (&trapOutputResult);
    assert (c_test_expect_message ("domain", 4, "*expected*") == 0);
    assert (c_test_expected_message_count () == 1);
    assert (c_test_get_expected_message (0, &expectedDomain, &expectedLevel, &expectedPattern) == 0);
    assert (strcmp (expectedDomain, "domain") == 0 && expectedLevel == 4 && strcmp (expectedPattern, "*expected*") == 0);
    assert (c_test_clear_expected_messages () == 0);
    assert (c_test_expected_message_count () == 0);
    assert (c_test_fail () == C_TEST_RESULT_FAIL);
    assert (c_test_skip ("reason") == C_TEST_RESULT_SKIP);
    assert (c_test_incomplete ("todo") == C_TEST_RESULT_INCOMPLETE);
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

    runner = c_test_runner_new ();
    suite = c_test_suite_new ("root");
    childSuite = c_test_suite_new ("child");
    fixtureCase =
        c_test_case_new ("fixture", sizeof (Fixture), &fixtureSeed, fixture_setup, fixture_test, fixture_teardown);
    assert (runner != NULL && suite != NULL && childSuite != NULL && fixtureCase != NULL);
    assert (c_test_suite_add_case (childSuite, fixtureCase) == 0);
    assert (c_test_suite_add_suite (suite, childSuite) == 0);
    assert (c_test_runner_add_suite (runner, suite) == 0);
    assert (c_test_runner_size (runner) == 1);
    assert (c_test_runner_get_name (runner, 0, &text) == 0 && strcmp (text, "/root/child/fixture") == 0);
    assert (c_test_runner_run_full (runner, &passed, &failed, &skipped, &incompleteCount) == 0 && passed == 1 &&
            failed == 0 && skipped == 0 && incompleteCount == 0);
    assert (fixtureEventCount == 3);
    assert (fixtureEvents[0] == 7 && fixtureEvents[1] == 8 && fixtureEvents[2] == 9);
    c_test_runner_free (runner);
    c_test_suite_free (suite);

    assert (c_test_init () == 0);
    assert (c_test_message ("global message") == 0);
    assert (c_test_summary ("global summary") == 0);
    assert (c_test_bug_base ("https://bugs.example/") == 0);
    assert (c_test_bug ("456") == 0);
    assert (c_test_add_func ("/global/func", global_func) == 0);
    assert (c_test_add_data_func ("/global/data", &globalData, global_data_func) == 0);
    assert (c_test_run () == 0);
    assert (global_func_count == 1);
    assert (global_data_count == 5);
    assert (c_test_init () == 0);
    assert (c_test_add_func ("/global/fail", global_fail_func) == 0);
    assert (c_test_run () == -1);
    return 0;
}
