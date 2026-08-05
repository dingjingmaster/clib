#include "test.h"

#include <clib/memory.h>
#include <clib/string-util.h>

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

struct _CTestRunner
{
    CTestEntry* entries;
    size_t      size;
    size_t      capacity;
    char*       filter;
};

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
