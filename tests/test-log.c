#include <clib/log.h>

#include <assert.h>
#include <string.h>

static void receive (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count,
                     void* userData)
{
    int* called = userData;
    assert (domain.size == 4 && memcmp (domain.data, "test", 4) == 0);
    assert (level == C_LOG_LEVEL_INFO && message.size == 2 && count == 1 && fields[0].name.size == 2);
    *called = 1;
}

int main (void)
{
    CLogField field = {c_string_view_from_cstr ("id"), c_string_view_from_cstr ("7")};
    int       called = 0;
    assert (c_log_emit (c_string_view_from_cstr ("test"), C_LOG_LEVEL_INFO, c_string_view_from_cstr ("ok"), &field, 1,
                        receive, &called) == 0);
    assert (called == 1);
    return 0;
}
