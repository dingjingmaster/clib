#ifndef CLIB_TEST_H
#define CLIB_TEST_H

#include <clib/macro.h>
#include <clib/string-view.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CTestRunner CTestRunner;
typedef struct _CTestSuite CTestSuite;
typedef struct _CTestCase CTestCase;
typedef int (*CTestFunc) (void* userData);
typedef void (*CTestSimpleFunc) (void);
typedef void (*CTestDataFunc) (const void* userData);
typedef void (*CTestFixtureFunc) (void* fixture, const void* userData);
typedef enum
{
    C_TEST_RESULT_PASS,
    C_TEST_RESULT_FAIL,
    C_TEST_RESULT_SKIP,
    C_TEST_RESULT_INCOMPLETE
} CTestResult;
typedef enum
{
    C_TEST_PERF_MINIMIZED,
    C_TEST_PERF_MAXIMIZED
} CTestPerfResultKind;
typedef CTestResult (*CTestResultFunc) (void* userData);
typedef struct
{
    int  exitCode;
    bool timedOut;
    char* stdoutData;
    char* stderrData;
} CTestTrapResult;

C_API CTestRunner* c_test_runner_new (void);
C_API void         c_test_runner_free (CTestRunner* runner);
C_API int          c_test_runner_add (CTestRunner* runner, const char* name, CTestFunc func, void* userData);
C_API int          c_test_runner_add_result (CTestRunner* runner, const char* name, CTestResultFunc func, void* userData);
C_API int          c_test_runner_add_suite (CTestRunner* runner, const CTestSuite* suite);
C_API int          c_test_runner_run (CTestRunner* runner, size_t* passed, size_t* failed);
C_API int          c_test_runner_run_full (CTestRunner* runner, size_t* passed, size_t* failed, size_t* skipped,
                                           size_t* incomplete);
C_API size_t       c_test_runner_size (const CTestRunner* runner);
C_API int          c_test_runner_run_one (CTestRunner* runner, size_t index, int* result);
C_API int          c_test_runner_get_name (const CTestRunner* runner, size_t index, const char** name);
C_API int          c_test_runner_set_filter (CTestRunner* runner, CStringView filter);
C_API int          c_test_runner_message (CTestRunner* runner, const char* message);
C_API size_t       c_test_runner_message_count (const CTestRunner* runner);
C_API int          c_test_runner_get_message (const CTestRunner* runner, size_t index, const char** message);
C_API int          c_test_runner_summary (CTestRunner* runner, const char* summary);
C_API size_t       c_test_runner_summary_count (const CTestRunner* runner);
C_API int          c_test_runner_get_summary (const CTestRunner* runner, size_t index, const char** summary);
C_API int          c_test_runner_bug_base (CTestRunner* runner, const char* uriPattern);
C_API int          c_test_runner_bug (CTestRunner* runner, const char* bugUriSnippet);
C_API size_t       c_test_runner_bug_count (const CTestRunner* runner);
C_API int          c_test_runner_get_bug (const CTestRunner* runner, size_t index, const char** bug);
C_API int          c_test_timer_start (void);
C_API double       c_test_timer_elapsed (void);
C_API double       c_test_timer_last (void);
C_API int          c_test_minimized_result (double quantity, const char* message);
C_API int          c_test_maximized_result (double quantity, const char* message);
C_API size_t       c_test_perf_result_count (void);
C_API int          c_test_perf_result_get (size_t index, CTestPerfResultKind* kind, double* quantity,
                                           const char** message);
C_API int          c_test_perf_result_clear (void);
C_API int          c_test_queue_free (void* data);
C_API int          c_test_queue_destroy (CDestroyNotify destroy, void* data);
C_API size_t       c_test_queue_count (void);
C_API int          c_test_queue_run (void);
C_API int          c_test_rand_int (int32_t* value);
C_API int          c_test_rand_int_range (int32_t begin, int32_t end, int32_t* value);
C_API int          c_test_rand_double (double* value);
C_API int          c_test_rand_double_range (double rangeStart, double rangeEnd, double* value);
C_API int          c_test_trap_subprocess (const char* executable, const char* const* argv, size_t argc,
                                           uint32_t timeoutMs, CTestTrapResult* result);
C_API int          c_test_trap_subprocess_full (const char* executable, const char* const* argv, size_t argc,
                                                uint32_t timeoutMs, CTestTrapResult* result);
C_API int          c_test_trap_subprocess_envp (const char* executable, const char* const* argv, size_t argc,
                                                const char* const* envp, uint32_t timeoutMs,
                                                CTestTrapResult* result);
C_API int          c_test_trap_subprocess_full_envp (const char* executable, const char* const* argv, size_t argc,
                                                     const char* const* envp, uint32_t timeoutMs,
                                                     CTestTrapResult* result);
C_API bool         c_test_trap_has_passed (const CTestTrapResult* result);
C_API bool         c_test_trap_has_failed (const CTestTrapResult* result);
C_API int          c_test_trap_get_stdout (const CTestTrapResult* result, const char** output);
C_API int          c_test_trap_get_stderr (const CTestTrapResult* result, const char** output);
C_API bool         c_test_trap_stdout_contains (const CTestTrapResult* result, const char* needle);
C_API bool         c_test_trap_stderr_contains (const CTestTrapResult* result, const char* needle);
C_API int          c_test_trap_assert_passed (const CTestTrapResult* result);
C_API int          c_test_trap_assert_failed (const CTestTrapResult* result);
C_API int          c_test_trap_assert_stdout (const CTestTrapResult* result, const char* needle);
C_API int          c_test_trap_assert_stderr (const CTestTrapResult* result, const char* needle);
C_API void         c_test_trap_result_clear (CTestTrapResult* result);
C_API int          c_test_init (void);
C_API int          c_test_run (void);
C_API int          c_test_add_func (const char* testPath, CTestSimpleFunc func);
C_API int          c_test_add_data_func (const char* testPath, const void* userData, CTestDataFunc func);
C_API int          c_test_message (const char* message);
C_API int          c_test_summary (const char* summary);
C_API int          c_test_bug_base (const char* uriPattern);
C_API int          c_test_bug (const char* bugUriSnippet);
C_API int          c_test_expect_message (const char* logDomain, int logLevel, const char* pattern);
C_API size_t       c_test_expected_message_count (void);
C_API int          c_test_get_expected_message (size_t index, const char** logDomain, int* logLevel,
                                                const char** pattern);
C_API int          c_test_clear_expected_messages (void);
C_API CTestResult  c_test_fail (void);
C_API CTestResult  c_test_skip (const char* reason);
C_API CTestResult  c_test_incomplete (const char* reason);
C_API CTestSuite*  c_test_suite_new (const char* name);
C_API void         c_test_suite_free (CTestSuite* suite);
C_API int          c_test_suite_add_case (CTestSuite* suite, CTestCase* testCase);
C_API int          c_test_suite_add_suite (CTestSuite* suite, CTestSuite* childSuite);
C_API CTestCase*   c_test_case_new (const char* name, size_t fixtureSize, const void* userData,
                                     CTestFixtureFunc setup, CTestFixtureFunc test, CTestFixtureFunc teardown);
C_API void         c_test_case_free (CTestCase* testCase);

C_END_EXTERN_C

#endif
