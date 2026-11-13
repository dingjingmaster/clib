#include <clib/json.h>

int main (void)
{
    CJsonParseFlags flags = C_JSON_PARSE_NONE;
    return flags == C_JSON_PARSE_NONE ? 0 : 1;
}
