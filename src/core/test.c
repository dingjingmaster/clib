#include "test.h"

#include <clib/memory.h>
#include <clib/random.h>
#include <clib/string-util.h>
#include <clib/timer.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

typedef struct
{
    char*     name;
    CTestFunc func;
    CTestResultFunc resultFunc;
    void*     userData;
} CTestEntry;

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
static CTestDestroyEntry*  c_test_destroy_queue;
static size_t              c_test_destroy_queue_size;
static CRandom*            c_test_random;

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

int c_test_runner_add (CTestRunner* runner, const char* name, CTestFunc func, void* userData)
{
    CTestEntry* entries;
    size_t      capacity;

    if (runner == NULL || name == NULL || func == NULL) {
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
    runner->entries[runner->size].resultFunc = NULL;
    runner->entries[runner->size].userData = userData;
    ++runner->size;
    return 0;
}

int c_test_runner_add_result (CTestRunner* runner, const char* name, CTestResultFunc func, void* userData)
{
    CTestEntry* entries;
    size_t      capacity;

    if (runner == NULL || name == NULL || func == NULL) {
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
    runner->entries[runner->size].func = NULL;
    runner->entries[runner->size].resultFunc = func;
    runner->entries[runner->size].userData = userData;
    ++runner->size;
    return 0;
}

static CTestResult c_test_runner_entry_result (const CTestEntry* entry)
{
    int result;

    if (entry->resultFunc != NULL)
        return entry->resultFunc (entry->userData);
    result = entry->func (entry->userData);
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
