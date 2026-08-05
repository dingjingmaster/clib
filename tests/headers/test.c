#include <clib/test.h>

int main (void)
{
    CTestRunner* runner = c_test_runner_new ();
    c_test_runner_free (runner);
    return 0;
}
