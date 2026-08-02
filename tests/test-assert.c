#include <clib/assert.h>

#include <assert.h>

static void report (const char* expression, const char* file, int line, void* userData)
{
    int* called = userData;
    assert (expression != NULL && file != NULL && line > 0);
    *called = 1;
}

int main (void)
{
    int called = 0;
    assert (c_assert_check (true, "true", __FILE__, 8, report, &called));
    assert (!c_assert_check (false, "x", __FILE__, 9, report, &called));
    assert (called == 1);
    return 0;
}
