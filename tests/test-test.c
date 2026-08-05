#include <clib/test.h>
#include <clib/string-view.h>

#include <assert.h>

static int pass (void* data)
{
    return data != NULL ? 0 : 1;
}

static int fail (void* data)
{
    (void)data;
    return 1;
}

int main (void)
{
    CTestRunner* runner = c_test_runner_new ();
    size_t       passed;
    size_t       failed;

    assert (runner != NULL);
    assert (c_test_runner_add (runner, "pass", pass, runner) == 0);
    assert (c_test_runner_add (runner, "fail", fail, NULL) == 0);
    assert (c_test_runner_size (runner) == 2);
    assert (c_test_runner_run (runner, &passed, &failed) == -1 && passed == 1 && failed == 1);
    assert (c_test_runner_set_filter (runner, c_string_view_from_cstr ("pass")) == 0);
    assert (c_test_runner_run (runner, &passed, &failed) == 0 && passed == 1 && failed == 0);
    c_test_runner_free (runner);
    return 0;
}
