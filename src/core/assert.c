#include "assert.h"

bool c_assert_check (bool condition, const char* expression, const char* file, int line, CAssertFunc callback,
                     void* userData)
{
    if (condition)
        return true;
    if (callback != NULL)
        callback (expression, file, line, userData);
    return false;
}
