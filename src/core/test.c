#include "test.h"

#include <clib/memory.h>
#include <clib/process.h>
#include <clib/random.h>
#include <clib/string-util.h>
#include <clib/timer.h>
#include <clib/time.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

typedef struct
{
    char*     name;
    CTestFunc func;
    CTestResultFunc resultFunc;
    void*     userData;
    const CTestCase* testCase;
} CTestEntry;

struct _CTestCase
{
    char*            name;
    size_t           fixtureSize;
    const void*      userData;
    CTestFixtureFunc setup;
    CTestFixtureFunc test;
    CTestFixtureFunc teardown;
};

struct _CTestSuite
{
    char*       name;
    CTestCase** cases;
    size_t      caseSize;
    size_t      caseCapacity;
    CTestSuite** suites;
    size_t       suiteSize;
    size_t       suiteCapacity;
};

typedef struct
{
    char** values;
    size_t size;
    size_t capacity;
} CTestStringList;

typedef struct
{
    CTestPerfResultKind kind;
    double              quantity;
    char*               message;
} CTestPerfResultEntry;

typedef struct
{
    CTestPerfResultEntry* entries;
    size_t                size;
    size_t                capacity;
} CTestPerfResultList;

typedef struct
{
    char* domain;
    int   level;
    char* pattern;
} CTestExpectedMessageEntry;

typedef struct
{
    CTestExpectedMessageEntry* entries;
    size_t                     size;
    size_t                     capacity;
} CTestExpectedMessageList;

typedef struct _CTestDestroyEntry CTestDestroyEntry;

struct _CTestDestroyEntry
{
    CDestroyNotify    destroy;
    void*             data;
    CTestDestroyEntry* next;
};

static CTimer c_test_user_timer;
static bool   c_test_user_timer_initialized;
static double c_test_user_timer_stamp;
static CTestPerfResultList c_test_perf_results;
static CTestExpectedMessageList c_test_expected_messages;
static CTestDestroyEntry*  c_test_destroy_queue;
static size_t              c_test_destroy_queue_size;
static CRandom*            c_test_random;
static CTestRunner*        c_test_default_runner;
static CTestResult         c_test_current_result = C_TEST_RESULT_PASS;

typedef struct
{
    CTestSimpleFunc func;
} CTestSimpleThunk;

typedef struct
{
    CTestDataFunc func;
    const void*   userData;
} CTestDataThunk;

struct _CTestRunner
{
    CTestEntry*     entries;
    size_t          size;
    size_t          capacity;
    char*           filter;
    char*           bugBase;
    CTestStringList messages;
    CTestStringList summaries;
    CTestStringList bugs;
};

static void c_test_string_list_clear (CTestStringList* list)
{
    size_t index;

    if (list == NULL) {
        return;
    }
    for (index = 0; index < list->size; ++index) {
        c_free (list->values[index]);
    }
    c_free (list->values);
}

static int c_test_string_list_append_owned (CTestStringList* list, char* value)
{
    char** values;
    size_t capacity;

    if (list == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (list->size == list->capacity) {
        capacity = list->capacity == 0 ? 4 : list->capacity * 2;
        if (capacity < list->capacity || capacity > SIZE_MAX / sizeof (*values)) {
            errno = ERANGE;
            return -1;
        }
        values = (char**)c_realloc (list->values, capacity * sizeof (*values));
        if (values == NULL) {
            return -1;
        }
        list->values = values;
        list->capacity = capacity;
    }
    list->values[list->size++] = value;
    return 0;
}

static int c_test_string_list_append (CTestStringList* list, const char* value)
{
    char* copy;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    copy = c_strdup (value);
    if (copy == NULL) {
        return -1;
    }
    if (c_test_string_list_append_owned (list, copy) != 0) {
        c_free (copy);
        return -1;
    }
    return 0;
}

static size_t c_test_string_list_size (const CTestStringList* list)
{
    return list == NULL ? 0 : list->size;
}

static int c_test_string_list_get (const CTestStringList* list, size_t index, const char** value)
{
    if (list == NULL || value == NULL || index >= list->size) {
        errno = EINVAL;
        return -1;
    }
    *value = list->values[index];
    return 0;
}

static void c_test_perf_result_list_clear (CTestPerfResultList* list)
{
    size_t index;

    if (list == NULL) {
        return;
    }
    for (index = 0; index < list->size; ++index) {
        c_free (list->entries[index].message);
    }
    c_free (list->entries);
    list->entries = NULL;
    list->size = 0;
    list->capacity = 0;
}

static void c_test_expected_message_list_clear (CTestExpectedMessageList* list)
{
    size_t index;

    if (list == NULL) {
        return;
    }
    for (index = 0; index < list->size; ++index) {
        c_free (list->entries[index].domain);
        c_free (list->entries[index].pattern);
    }
    c_free (list->entries);
    list->entries = NULL;
    list->size = 0;
    list->capacity = 0;
}

static int c_test_expected_message_list_append (CTestExpectedMessageList* list, const char* domain, int level,
                                                const char* pattern)
{
    CTestExpectedMessageEntry* entries;
    size_t                     capacity;
    char*                      domainCopy = NULL;
    char*                      patternCopy;

    if (list == NULL || pattern == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (domain != NULL) {
        domainCopy = c_strdup (domain);
        if (domainCopy == NULL) {
            return -1;
        }
    }
    patternCopy = c_strdup (pattern);
    if (patternCopy == NULL) {
        c_free (domainCopy);
        return -1;
    }
    if (list->size == list->capacity) {
        capacity = list->capacity == 0 ? 4 : list->capacity * 2;
        if (capacity < list->capacity || capacity > SIZE_MAX / sizeof (*entries)) {
            c_free (domainCopy);
            c_free (patternCopy);
            errno = ERANGE;
            return -1;
        }
        entries = (CTestExpectedMessageEntry*)c_realloc (list->entries, capacity * sizeof (*entries));
        if (entries == NULL) {
            c_free (domainCopy);
            c_free (patternCopy);
            return -1;
        }
        list->entries = entries;
        list->capacity = capacity;
    }
    list->entries[list->size].domain = domainCopy;
    list->entries[list->size].level = level;
    list->entries[list->size].pattern = patternCopy;
    ++list->size;
    return 0;
}

static int c_test_perf_result_list_append (CTestPerfResultList* list, CTestPerfResultKind kind, double quantity,
                                           const char* message)
{
    CTestPerfResultEntry* entries;
    size_t                capacity;
    char*                 copy;

    if (list == NULL || message == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (list->size == list->capacity) {
        capacity = list->capacity == 0 ? 4 : list->capacity * 2;
        if (capacity < list->capacity || capacity > SIZE_MAX / sizeof (*entries)) {
            errno = ERANGE;
            return -1;
        }
        entries = (CTestPerfResultEntry*)c_realloc (list->entries, capacity * sizeof (*entries));
        if (entries == NULL) {
            return -1;
        }
        list->entries = entries;
        list->capacity = capacity;
    }
    copy = c_strdup (message);
    if (copy == NULL) {
        return -1;
    }
    list->entries[list->size].kind = kind;
    list->entries[list->size].quantity = quantity;
    list->entries[list->size].message = copy;
    ++list->size;
    return 0;
}

static CRandom* c_test_random_get (void)
{
    if (c_test_random == NULL) {
        c_test_random = c_random_new (UINT64_C (0x4354455357545553));
    }
    return c_test_random;
}

static int c_test_capture_append (char** text, size_t* size, const char* data, size_t dataSize)
{
    char*  output;
    size_t currentSize;

    if (text == NULL || size == NULL || (data == NULL && dataSize != 0)) {
        errno = EINVAL;
        return -1;
    }
    currentSize = *size;
    if (currentSize > SIZE_MAX - dataSize - 1u) {
        errno = ERANGE;
        return -1;
    }
    output = (char*)c_realloc (*text, currentSize + dataSize + 1u);
    if (output == NULL) {
        return -1;
    }
    if (dataSize != 0) {
        memcpy (output + currentSize, data, dataSize);
    }
    output[currentSize + dataSize] = '\0';
    *text = output;
    *size = currentSize + dataSize;
    return 0;
}

static void c_test_current_result_reset (void)
{
    c_test_current_result = C_TEST_RESULT_PASS;
}

static CTestResult c_test_current_result_take (void)
{
    CTestResult result = c_test_current_result;

    c_test_current_result = C_TEST_RESULT_PASS;
    return result;
}

static int c_test_simple_thunk_run (void* userData)
{
    CTestSimpleThunk* thunk = (CTestSimpleThunk*)userData;
    CTestResult       result;

    c_test_current_result_reset ();
    thunk->func ();
    result = c_test_current_result_take ();
    return result == C_TEST_RESULT_PASS ? 0 : (int)result + 1;
}

static int c_test_data_thunk_run (void* userData)
{
    CTestDataThunk* thunk = (CTestDataThunk*)userData;
    CTestResult     result;

    c_test_current_result_reset ();
    thunk->func (thunk->userData);
    result = c_test_current_result_take ();
    return result == C_TEST_RESULT_PASS ? 0 : (int)result + 1;
}

static void c_test_thunk_free (void* data)
{
    c_free (data);
}

CTestRunner* c_test_runner_new (void)
{
    return (CTestRunner*)c_malloc0 (sizeof (CTestRunner));
}

void c_test_runner_free (CTestRunner* runner)
{
    size_t index;

    if (runner == NULL)
        return;
    for (index = 0; index < runner->size; ++index)
        c_free (runner->entries[index].name);
    c_free (runner->filter);
    c_free (runner->bugBase);
    c_test_string_list_clear (&runner->messages);
    c_test_string_list_clear (&runner->summaries);
    c_test_string_list_clear (&runner->bugs);
    c_free (runner->entries);
    c_free (runner);
}

static int c_test_runner_add_entry (CTestRunner* runner, const char* name, CTestFunc func,
                                    CTestResultFunc resultFunc, void* userData, const CTestCase* testCase)
{
    CTestEntry* entries;
    size_t      capacity;

    if (runner == NULL || name == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (runner->size == runner->capacity) {
        capacity = runner->capacity == 0 ? 4 : runner->capacity * 2;
        if (capacity < runner->capacity || capacity > SIZE_MAX / sizeof (CTestEntry)) {
            errno = ERANGE;
            return -1;
        }
        entries = (CTestEntry*)c_realloc (runner->entries, capacity * sizeof (CTestEntry));
        if (entries == NULL)
            return -1;
        runner->entries = entries;
        runner->capacity = capacity;
    }
    runner->entries[runner->size].name = c_strdup (name);
    if (runner->entries[runner->size].name == NULL)
        return -1;
    runner->entries[runner->size].func = func;
    runner->entries[runner->size].resultFunc = resultFunc;
    runner->entries[runner->size].userData = userData;
    runner->entries[runner->size].testCase = testCase;
    ++runner->size;
    return 0;
}

int c_test_runner_add (CTestRunner* runner, const char* name, CTestFunc func, void* userData)
{
    if (runner == NULL || name == NULL || func == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_test_runner_add_entry (runner, name, func, NULL, userData, NULL);
}

int c_test_runner_add_result (CTestRunner* runner, const char* name, CTestResultFunc func, void* userData)
{
    if (runner == NULL || name == NULL || func == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_test_runner_add_entry (runner, name, NULL, func, userData, NULL);
}

static char* c_test_path_join (const char* prefix, const char* name)
{
    size_t prefixSize;
    size_t nameSize;
    char*  result;

    if (prefix == NULL || name == NULL) {
        errno = EINVAL;
        return NULL;
    }
    prefixSize = strlen (prefix);
    nameSize = strlen (name);
    if (prefixSize > SIZE_MAX - nameSize - 2u) {
        errno = ERANGE;
        return NULL;
    }
    result = (char*)c_malloc (prefixSize + nameSize + 2u);
    if (result == NULL)
        return NULL;
    memcpy (result, prefix, prefixSize);
    result[prefixSize] = '/';
    memcpy (result + prefixSize + 1u, name, nameSize);
    result[prefixSize + nameSize + 1u] = '\0';
    return result;
}

static int c_test_runner_add_suite_internal (CTestRunner* runner, const CTestSuite* suite, const char* prefix)
{
    char*  suitePath;
    size_t index;

    if (suite == NULL || suite->name == NULL) {
        errno = EINVAL;
        return -1;
    }
    suitePath = c_test_path_join (prefix, suite->name);
    if (suitePath == NULL)
        return -1;
    for (index = 0; index < suite->caseSize; ++index) {
        char* casePath = c_test_path_join (suitePath, suite->cases[index]->name);

        if (casePath == NULL) {
            c_free (suitePath);
            return -1;
        }
        if (c_test_runner_add_entry (runner, casePath, NULL, NULL, NULL, suite->cases[index]) != 0) {
            c_free (casePath);
            c_free (suitePath);
            return -1;
        }
        c_free (casePath);
    }
    for (index = 0; index < suite->suiteSize; ++index) {
        if (c_test_runner_add_suite_internal (runner, suite->suites[index], suitePath) != 0) {
            c_free (suitePath);
            return -1;
        }
    }
    c_free (suitePath);
    return 0;
}

int c_test_runner_add_suite (CTestRunner* runner, const CTestSuite* suite)
{
    if (runner == NULL || suite == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_test_runner_add_suite_internal (runner, suite, "");
}

static CTestResult c_test_runner_entry_result (const CTestEntry* entry)
{
    int result;
    void* fixture;

    c_test_current_result_reset ();
    if (entry->testCase != NULL) {
        fixture = NULL;
        if (entry->testCase->fixtureSize != 0) {
            fixture = c_malloc0 (entry->testCase->fixtureSize);
            if (fixture == NULL)
                return C_TEST_RESULT_FAIL;
        }
        if (entry->testCase->setup != NULL)
            entry->testCase->setup (fixture, entry->testCase->userData);
        entry->testCase->test (fixture, entry->testCase->userData);
        if (entry->testCase->teardown != NULL)
            entry->testCase->teardown (fixture, entry->testCase->userData);
        c_free (fixture);
        return c_test_current_result_take ();
    }

    if (entry->resultFunc != NULL)
        return entry->resultFunc (entry->userData);
    result = entry->func (entry->userData);
    if (result >= (int)C_TEST_RESULT_FAIL + 1 && result <= (int)C_TEST_RESULT_INCOMPLETE + 1)
        return (CTestResult)(result - 1);
    return result == 0 ? C_TEST_RESULT_PASS : C_TEST_RESULT_FAIL;
}

int c_test_runner_run (CTestRunner* runner, size_t* passed, size_t* failed)
{
    size_t skipped;
    size_t incomplete;

    return c_test_runner_run_full (runner, passed, failed, &skipped, &incomplete);
}

int c_test_runner_run_full (CTestRunner* runner, size_t* passed, size_t* failed, size_t* skipped, size_t* incomplete)
{
    size_t index;
    size_t passedCount = 0;
    size_t failedCount = 0;
    size_t skippedCount = 0;
    size_t incompleteCount = 0;
    CTestResult result;

    if (runner == NULL || passed == NULL || failed == NULL || skipped == NULL || incomplete == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < runner->size; ++index) {
        if (runner->filter != NULL && strstr (runner->entries[index].name, runner->filter) == NULL)
            continue;
        result = c_test_runner_entry_result (&runner->entries[index]);
        if (result == C_TEST_RESULT_PASS)
            ++passedCount;
        else if (result == C_TEST_RESULT_FAIL)
            ++failedCount;
        else if (result == C_TEST_RESULT_SKIP)
            ++skippedCount;
        else if (result == C_TEST_RESULT_INCOMPLETE)
            ++incompleteCount;
        else {
            errno = EINVAL;
            return -1;
        }
    }
    *passed = passedCount;
    *failed = failedCount;
    *skipped = skippedCount;
    *incomplete = incompleteCount;
    return failedCount == 0 ? 0 : -1;
}

int c_test_runner_set_filter (CTestRunner* runner, CStringView filter)
{
    char* value = NULL;

    if (runner == NULL || (filter.data == NULL && filter.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (filter.data != NULL) {
        value = (char*)c_malloc (filter.size + 1);
        if (value == NULL)
            return -1;
        memcpy (value, filter.data, filter.size);
        value[filter.size] = '\0';
    }
    c_free (runner->filter);
    runner->filter = value;
    return 0;
}

size_t c_test_runner_size (const CTestRunner* runner)
{
    return runner == NULL ? 0 : runner->size;
}

int c_test_runner_run_one (CTestRunner* runner, size_t index, int* result)
{
    if (runner == NULL || result == NULL || index >= runner->size) {
        errno = EINVAL;
        return -1;
    }
    *result = (int)c_test_runner_entry_result (&runner->entries[index]);
    return 0;
}

int c_test_runner_get_name (const CTestRunner* runner, size_t index, const char** name)
{
    if (runner == NULL || name == NULL || index >= runner->size) {
        errno = EINVAL;
        return -1;
    }
    *name = runner->entries[index].name;
    return 0;
}

int c_test_runner_message (CTestRunner* runner, const char* message)
{
    if (runner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_test_string_list_append (&runner->messages, message);
}

size_t c_test_runner_message_count (const CTestRunner* runner)
{
    return runner == NULL ? 0 : c_test_string_list_size (&runner->messages);
}

int c_test_runner_get_message (const CTestRunner* runner, size_t index, const char** message)
{
    if (runner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_test_string_list_get (&runner->messages, index, message);
}

int c_test_runner_summary (CTestRunner* runner, const char* summary)
{
    if (runner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_test_string_list_append (&runner->summaries, summary);
}

size_t c_test_runner_summary_count (const CTestRunner* runner)
{
    return runner == NULL ? 0 : c_test_string_list_size (&runner->summaries);
}

int c_test_runner_get_summary (const CTestRunner* runner, size_t index, const char** summary)
{
    if (runner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_test_string_list_get (&runner->summaries, index, summary);
}

int c_test_runner_bug_base (CTestRunner* runner, const char* uriPattern)
{
    char* copy;

    if (runner == NULL || uriPattern == NULL) {
        errno = EINVAL;
        return -1;
    }
    copy = c_strdup (uriPattern);
    if (copy == NULL) {
        return -1;
    }
    c_free (runner->bugBase);
    runner->bugBase = copy;
    return 0;
}

int c_test_runner_bug (CTestRunner* runner, const char* bugUriSnippet)
{
    char*  bug;
    size_t baseSize;
    size_t snippetSize;

    if (runner == NULL || bugUriSnippet == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (runner->bugBase == NULL) {
        return c_test_string_list_append (&runner->bugs, bugUriSnippet);
    }
    baseSize = strlen (runner->bugBase);
    snippetSize = strlen (bugUriSnippet);
    if (baseSize > SIZE_MAX - snippetSize - 1) {
        errno = ERANGE;
        return -1;
    }
    bug = (char*)c_malloc (baseSize + snippetSize + 1);
    if (bug == NULL) {
        return -1;
    }
    memcpy (bug, runner->bugBase, baseSize);
    memcpy (bug + baseSize, bugUriSnippet, snippetSize + 1);
    if (c_test_string_list_append_owned (&runner->bugs, bug) != 0) {
        c_free (bug);
        return -1;
    }
    return 0;
}

size_t c_test_runner_bug_count (const CTestRunner* runner)
{
    return runner == NULL ? 0 : c_test_string_list_size (&runner->bugs);
}

int c_test_runner_get_bug (const CTestRunner* runner, size_t index, const char** bug)
{
    if (runner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_test_string_list_get (&runner->bugs, index, bug);
}

int c_test_timer_start (void)
{
    if (!c_test_user_timer_initialized) {
        if (c_timer_init (&c_test_user_timer) != 0) {
            return -1;
        }
        c_test_user_timer_initialized = true;
    }
    if (c_timer_start (&c_test_user_timer) != 0) {
        return -1;
    }
    c_test_user_timer_stamp = 0.0;
    return 0;
}

double c_test_timer_elapsed (void)
{
    int64_t elapsedUs;

    if (!c_test_user_timer_initialized) {
        c_test_user_timer_stamp = 0.0;
        return 0.0;
    }
    if (c_timer_elapsed_us (&c_test_user_timer, &elapsedUs) != 0) {
        c_test_user_timer_stamp = 0.0;
        return 0.0;
    }
    c_test_user_timer_stamp = (double)elapsedUs / 1000000.0;
    return c_test_user_timer_stamp;
}

double c_test_timer_last (void)
{
    return c_test_user_timer_stamp;
}

int c_test_minimized_result (double quantity, const char* message)
{
    return c_test_perf_result_list_append (&c_test_perf_results, C_TEST_PERF_MINIMIZED, quantity, message);
}

int c_test_maximized_result (double quantity, const char* message)
{
    return c_test_perf_result_list_append (&c_test_perf_results, C_TEST_PERF_MAXIMIZED, quantity, message);
}

size_t c_test_perf_result_count (void)
{
    return c_test_perf_results.size;
}

int c_test_perf_result_get (size_t index, CTestPerfResultKind* kind, double* quantity, const char** message)
{
    CTestPerfResultEntry* entry;

    if (index >= c_test_perf_results.size) {
        errno = EINVAL;
        return -1;
    }
    entry = &c_test_perf_results.entries[index];
    if (kind != NULL) {
        *kind = entry->kind;
    }
    if (quantity != NULL) {
        *quantity = entry->quantity;
    }
    if (message != NULL) {
        *message = entry->message;
    }
    return 0;
}

int c_test_perf_result_clear (void)
{
    c_test_perf_result_list_clear (&c_test_perf_results);
    return 0;
}

int c_test_queue_free (void* data)
{
    if (data == NULL) {
        return 0;
    }
    return c_test_queue_destroy (c_free, data);
}

int c_test_queue_destroy (CDestroyNotify destroy, void* data)
{
    CTestDestroyEntry* entry;

    if (destroy == NULL) {
        errno = EINVAL;
        return -1;
    }
    entry = (CTestDestroyEntry*)c_malloc0 (sizeof (*entry));
    if (entry == NULL) {
        return -1;
    }
    entry->destroy = destroy;
    entry->data = data;
    entry->next = c_test_destroy_queue;
    c_test_destroy_queue = entry;
    ++c_test_destroy_queue_size;
    return 0;
}

size_t c_test_queue_count (void)
{
    return c_test_destroy_queue_size;
}

int c_test_queue_run (void)
{
    CTestDestroyEntry* entry;
    CTestDestroyEntry* next;

    entry = c_test_destroy_queue;
    c_test_destroy_queue = NULL;
    c_test_destroy_queue_size = 0;
    while (entry != NULL) {
        next = entry->next;
        entry->destroy (entry->data);
        c_free (entry);
        entry = next;
    }
    return 0;
}

int c_test_rand_int (int32_t* value)
{
    uint32_t sample;
    CRandom* random;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    random = c_test_random_get ();
    if (random == NULL) {
        return -1;
    }
    if (c_random_next_uint32 (random, &sample) != 0) {
        return -1;
    }
    *value = (int32_t)sample;
    return 0;
}

int c_test_rand_int_range (int32_t begin, int32_t end, int32_t* value)
{
    int64_t  span;
    uint32_t offset;
    CRandom* random;

    if (value == NULL || begin >= end) {
        errno = EINVAL;
        return -1;
    }
    random = c_test_random_get ();
    if (random == NULL) {
        return -1;
    }
    span = (int64_t)end - (int64_t)begin;
    if (c_random_int_range (random, 0, (uint32_t)span, &offset) != 0) {
        return -1;
    }
    *value = (int32_t)((int64_t)begin + (int64_t)offset);
    return 0;
}

int c_test_rand_double (double* value)
{
    CRandom* random;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    random = c_test_random_get ();
    if (random == NULL) {
        return -1;
    }
    return c_random_next_double (random, value);
}

int c_test_rand_double_range (double rangeStart, double rangeEnd, double* value)
{
    double sample;

    if (value == NULL || !(rangeStart < rangeEnd)) {
        errno = EINVAL;
        return -1;
    }
    if (c_test_rand_double (&sample) != 0) {
        return -1;
    }
    *value = rangeStart + (rangeEnd - rangeStart) * sample;
    return 0;
}

int c_test_trap_subprocess (const char* executable, const char* const* argv, size_t argc, uint32_t timeoutMs,
                            CTestTrapResult* result)
{
    if (c_test_trap_subprocess_full_envp (executable, argv, argc, NULL, timeoutMs, result) != 0) {
        return -1;
    }
    c_free (result->stdoutData);
    c_free (result->stderrData);
    result->stdoutData = NULL;
    result->stderrData = NULL;
    return 0;
}

int c_test_trap_subprocess_full (const char* executable, const char* const* argv, size_t argc, uint32_t timeoutMs,
                                 CTestTrapResult* result)
{
    return c_test_trap_subprocess_full_envp (executable, argv, argc, NULL, timeoutMs, result);
}

int c_test_trap_subprocess_envp (const char* executable, const char* const* argv, size_t argc,
                                 const char* const* envp, uint32_t timeoutMs, CTestTrapResult* result)
{
    if (c_test_trap_subprocess_full_envp (executable, argv, argc, envp, timeoutMs, result) != 0) {
        return -1;
    }
    c_free (result->stdoutData);
    c_free (result->stderrData);
    result->stdoutData = NULL;
    result->stderrData = NULL;
    return 0;
}

int c_test_trap_subprocess_full_envp (const char* executable, const char* const* argv, size_t argc,
                                      const char* const* envp, uint32_t timeoutMs, CTestTrapResult* result)
{
    CProcess* process;
    int       exitCode;
    int64_t   deadline;
    char      buffer[4096];
    size_t    stdoutSize = 0;
    size_t    stderrSize = 0;
    bool      stdoutOpen = true;
    bool      stderrOpen = true;
    bool      waited = false;

    if (executable == NULL || argv == NULL || argc == 0 || result == NULL) {
        errno = EINVAL;
        return -1;
    }
    result->exitCode = -1;
    result->timedOut = false;
    result->stdoutData = NULL;
    result->stderrData = NULL;
    if (c_time_monotonic_us (&deadline) != 0) {
        return -1;
    }
    deadline += (int64_t)timeoutMs * 1000;
    process = envp == NULL ? c_process_spawn_search_path_with_pipes (executable, argv, argc, NULL)
                           : c_process_spawn_with_pipes (executable, argv, argc, envp);
    if (process == NULL)
        return -1;
    (void)c_process_close_stdin (process);
    while (!waited || stdoutOpen || stderrOpen) {
        int64_t now;

        if (stdoutOpen) {
            size_t transferred = 0;

            if (c_process_read_stdout_timeout (process, buffer, sizeof (buffer), &transferred, 1) == 0) {
                if (transferred == 0) {
                    stdoutOpen = false;
                    (void)c_process_close_stdout (process);
                } else if (c_test_capture_append (&result->stdoutData, &stdoutSize, buffer, transferred) != 0) {
                    int savedErrno = errno;

                    c_test_trap_result_clear (result);
                    (void)c_process_terminate (process);
                    (void)c_process_wait_shared (process, &exitCode);
                    (void)c_process_free (process);
                    errno = savedErrno;
                    return -1;
                }
            } else if (errno != ETIMEDOUT) {
                stdoutOpen = false;
                (void)c_process_close_stdout (process);
            }
        }
        if (stderrOpen) {
            size_t transferred = 0;

            if (c_process_read_stderr_timeout (process, buffer, sizeof (buffer), &transferred, 1) == 0) {
                if (transferred == 0) {
                    stderrOpen = false;
                    (void)c_process_close_stderr (process);
                } else if (c_test_capture_append (&result->stderrData, &stderrSize, buffer, transferred) != 0) {
                    int savedErrno = errno;

                    c_test_trap_result_clear (result);
                    (void)c_process_terminate (process);
                    (void)c_process_wait_shared (process, &exitCode);
                    (void)c_process_free (process);
                    errno = savedErrno;
                    return -1;
                }
            } else if (errno != ETIMEDOUT) {
                stderrOpen = false;
                (void)c_process_close_stderr (process);
            }
        }
        if (!waited) {
            if (c_process_wait_timeout (process, 1, &exitCode) == 0) {
                waited = true;
            } else if (errno != ETIMEDOUT) {
                int savedErrno = errno;

                c_test_trap_result_clear (result);
                (void)c_process_free (process);
                errno = savedErrno;
                return -1;
            }
        }
        if (!waited && c_time_monotonic_us (&now) == 0 && now >= deadline) {
            (void)c_process_terminate (process);
            (void)c_process_wait_shared (process, &exitCode);
            result->exitCode = -1;
            result->timedOut = true;
            (void)c_process_free (process);
            errno = ETIMEDOUT;
            return -1;
        }
    }
    result->exitCode = exitCode;
    result->timedOut = false;
    if (!c_process_free (process))
        return -1;
    return 0;
}

bool c_test_trap_has_passed (const CTestTrapResult* result)
{
    return result != NULL && !result->timedOut && result->exitCode == 0;
}

bool c_test_trap_has_failed (const CTestTrapResult* result)
{
    return result != NULL && !result->timedOut && result->exitCode != 0;
}

int c_test_trap_get_stdout (const CTestTrapResult* result, const char** output)
{
    if (result == NULL || output == NULL) {
        errno = EINVAL;
        return -1;
    }
    *output = result->stdoutData != NULL ? result->stdoutData : "";
    return 0;
}

int c_test_trap_get_stderr (const CTestTrapResult* result, const char** output)
{
    if (result == NULL || output == NULL) {
        errno = EINVAL;
        return -1;
    }
    *output = result->stderrData != NULL ? result->stderrData : "";
    return 0;
}

bool c_test_trap_stdout_contains (const CTestTrapResult* result, const char* needle)
{
    return result != NULL && needle != NULL && result->stdoutData != NULL && strstr (result->stdoutData, needle) != NULL;
}

bool c_test_trap_stderr_contains (const CTestTrapResult* result, const char* needle)
{
    return result != NULL && needle != NULL && result->stderrData != NULL && strstr (result->stderrData, needle) != NULL;
}

int c_test_trap_assert_passed (const CTestTrapResult* result)
{
    if (result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!c_test_trap_has_passed (result)) {
        errno = EIO;
        return -1;
    }
    return 0;
}

int c_test_trap_assert_failed (const CTestTrapResult* result)
{
    if (result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!c_test_trap_has_failed (result)) {
        errno = EIO;
        return -1;
    }
    return 0;
}

int c_test_trap_assert_stdout (const CTestTrapResult* result, const char* needle)
{
    if (result == NULL || needle == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!c_test_trap_stdout_contains (result, needle)) {
        errno = ENOENT;
        return -1;
    }
    return 0;
}

int c_test_trap_assert_stderr (const CTestTrapResult* result, const char* needle)
{
    if (result == NULL || needle == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!c_test_trap_stderr_contains (result, needle)) {
        errno = ENOENT;
        return -1;
    }
    return 0;
}

void c_test_trap_result_clear (CTestTrapResult* result)
{
    if (result == NULL) {
        return;
    }
    c_free (result->stdoutData);
    c_free (result->stderrData);
    result->exitCode = -1;
    result->timedOut = false;
    result->stdoutData = NULL;
    result->stderrData = NULL;
}

int c_test_init (void)
{
    if (c_test_default_runner != NULL) {
        c_test_runner_free (c_test_default_runner);
    }
    c_test_default_runner = c_test_runner_new ();
    return c_test_default_runner == NULL ? -1 : 0;
}

int c_test_run (void)
{
    size_t passed;
    size_t failed;
    size_t skipped;
    size_t incomplete;
    int    result;

    if (c_test_default_runner == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_test_runner_run_full (c_test_default_runner, &passed, &failed, &skipped, &incomplete);
    c_test_runner_free (c_test_default_runner);
    c_test_default_runner = NULL;
    return result;
}

int c_test_add_func (const char* testPath, CTestSimpleFunc func)
{
    CTestSimpleThunk* thunk;

    if (testPath == NULL || func == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_test_default_runner == NULL && c_test_init () != 0) {
        return -1;
    }
    thunk = (CTestSimpleThunk*)c_malloc0 (sizeof (*thunk));
    if (thunk == NULL) {
        return -1;
    }
    thunk->func = func;
    if (c_test_queue_destroy (c_test_thunk_free, thunk) != 0) {
        c_free (thunk);
        return -1;
    }
    return c_test_runner_add (c_test_default_runner, testPath, c_test_simple_thunk_run, thunk);
}

int c_test_add_data_func (const char* testPath, const void* userData, CTestDataFunc func)
{
    CTestDataThunk* thunk;

    if (testPath == NULL || func == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_test_default_runner == NULL && c_test_init () != 0) {
        return -1;
    }
    thunk = (CTestDataThunk*)c_malloc0 (sizeof (*thunk));
    if (thunk == NULL) {
        return -1;
    }
    thunk->func = func;
    thunk->userData = userData;
    if (c_test_queue_destroy (c_test_thunk_free, thunk) != 0) {
        c_free (thunk);
        return -1;
    }
    return c_test_runner_add (c_test_default_runner, testPath, c_test_data_thunk_run, thunk);
}

static int c_test_ensure_default_runner (void)
{
    return c_test_default_runner != NULL ? 0 : c_test_init ();
}

int c_test_message (const char* message)
{
    if (message == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_test_ensure_default_runner () != 0)
        return -1;
    return c_test_runner_message (c_test_default_runner, message);
}

int c_test_summary (const char* summary)
{
    if (summary == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_test_ensure_default_runner () != 0)
        return -1;
    return c_test_runner_summary (c_test_default_runner, summary);
}

int c_test_bug_base (const char* uriPattern)
{
    if (uriPattern == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_test_ensure_default_runner () != 0)
        return -1;
    return c_test_runner_bug_base (c_test_default_runner, uriPattern);
}

int c_test_bug (const char* bugUriSnippet)
{
    if (bugUriSnippet == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_test_ensure_default_runner () != 0)
        return -1;
    return c_test_runner_bug (c_test_default_runner, bugUriSnippet);
}

int c_test_expect_message (const char* logDomain, int logLevel, const char* pattern)
{
    return c_test_expected_message_list_append (&c_test_expected_messages, logDomain, logLevel, pattern);
}

size_t c_test_expected_message_count (void)
{
    return c_test_expected_messages.size;
}

int c_test_get_expected_message (size_t index, const char** logDomain, int* logLevel, const char** pattern)
{
    if (logDomain == NULL || logLevel == NULL || pattern == NULL || index >= c_test_expected_messages.size) {
        errno = EINVAL;
        return -1;
    }
    *logDomain = c_test_expected_messages.entries[index].domain != NULL ? c_test_expected_messages.entries[index].domain : "";
    *logLevel = c_test_expected_messages.entries[index].level;
    *pattern = c_test_expected_messages.entries[index].pattern;
    return 0;
}

int c_test_clear_expected_messages (void)
{
    c_test_expected_message_list_clear (&c_test_expected_messages);
    return 0;
}

CTestResult c_test_fail (void)
{
    c_test_current_result = C_TEST_RESULT_FAIL;
    return C_TEST_RESULT_FAIL;
}

CTestResult c_test_skip (const char* reason)
{
    if (reason != NULL)
        (void)c_test_message (reason);
    c_test_current_result = C_TEST_RESULT_SKIP;
    return C_TEST_RESULT_SKIP;
}

CTestResult c_test_incomplete (const char* reason)
{
    if (reason != NULL)
        (void)c_test_message (reason);
    c_test_current_result = C_TEST_RESULT_INCOMPLETE;
    return C_TEST_RESULT_INCOMPLETE;
}

CTestSuite* c_test_suite_new (const char* name)
{
    CTestSuite* suite;

    if (name == NULL) {
        errno = EINVAL;
        return NULL;
    }
    suite = (CTestSuite*)c_malloc0 (sizeof (*suite));
    if (suite == NULL)
        return NULL;
    suite->name = c_strdup (name);
    if (suite->name == NULL) {
        c_free (suite);
        return NULL;
    }
    return suite;
}

void c_test_case_free (CTestCase* testCase)
{
    if (testCase == NULL)
        return;
    c_free (testCase->name);
    c_free (testCase);
}

void c_test_suite_free (CTestSuite* suite)
{
    size_t index;

    if (suite == NULL)
        return;
    for (index = 0; index < suite->caseSize; ++index)
        c_test_case_free (suite->cases[index]);
    for (index = 0; index < suite->suiteSize; ++index)
        c_test_suite_free (suite->suites[index]);
    c_free (suite->cases);
    c_free (suite->suites);
    c_free (suite->name);
    c_free (suite);
}

CTestCase* c_test_case_new (const char* name, size_t fixtureSize, const void* userData, CTestFixtureFunc setup,
                            CTestFixtureFunc test, CTestFixtureFunc teardown)
{
    CTestCase* testCase;

    if (name == NULL || test == NULL) {
        errno = EINVAL;
        return NULL;
    }
    testCase = (CTestCase*)c_malloc0 (sizeof (*testCase));
    if (testCase == NULL)
        return NULL;
    testCase->name = c_strdup (name);
    if (testCase->name == NULL) {
        c_free (testCase);
        return NULL;
    }
    testCase->fixtureSize = fixtureSize;
    testCase->userData = userData;
    testCase->setup = setup;
    testCase->test = test;
    testCase->teardown = teardown;
    return testCase;
}

int c_test_suite_add_case (CTestSuite* suite, CTestCase* testCase)
{
    CTestCase** cases;
    size_t      capacity;

    if (suite == NULL || testCase == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (suite->caseSize == suite->caseCapacity) {
        capacity = suite->caseCapacity == 0 ? 4 : suite->caseCapacity * 2;
        if (capacity < suite->caseCapacity || capacity > SIZE_MAX / sizeof (*cases)) {
            errno = ERANGE;
            return -1;
        }
        cases = (CTestCase**)c_realloc (suite->cases, capacity * sizeof (*cases));
        if (cases == NULL)
            return -1;
        suite->cases = cases;
        suite->caseCapacity = capacity;
    }
    suite->cases[suite->caseSize++] = testCase;
    return 0;
}

int c_test_suite_add_suite (CTestSuite* suite, CTestSuite* childSuite)
{
    CTestSuite** suites;
    size_t       capacity;

    if (suite == NULL || childSuite == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (suite->suiteSize == suite->suiteCapacity) {
        capacity = suite->suiteCapacity == 0 ? 4 : suite->suiteCapacity * 2;
        if (capacity < suite->suiteCapacity || capacity > SIZE_MAX / sizeof (*suites)) {
            errno = ERANGE;
            return -1;
        }
        suites = (CTestSuite**)c_realloc (suite->suites, capacity * sizeof (*suites));
        if (suites == NULL)
            return -1;
        suite->suites = suites;
        suite->suiteCapacity = capacity;
    }
    suite->suites[suite->suiteSize++] = childSuite;
    return 0;
}
