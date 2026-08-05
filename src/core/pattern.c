#include "pattern.h"

CPatternSpec* c_pattern_spec_new (CStringView pattern)
{
    return c_glob_pattern_new (pattern);
}

CPatternSpec* c_pattern_spec_copy (const CPatternSpec* pattern)
{
    return c_glob_pattern_copy (pattern);
}

void c_pattern_spec_free (CPatternSpec* pattern)
{
    c_glob_pattern_free (pattern);
}

int c_pattern_spec_match (const CPatternSpec* pattern, CStringView text, bool* matched)
{
    return c_glob_pattern_match (pattern, text, matched);
}

bool c_pattern_spec_equal (const CPatternSpec* first, const CPatternSpec* second)
{
    return c_glob_pattern_equal (first, second);
}
