#include <clib/regex.h>

#include <assert.h>

int main (void)
{
    assert (c_regex_get_pattern (NULL).data == NULL);
    assert (c_regex_get_capture_count (NULL) == 0);
    assert (c_regex_match_info_fetch (NULL, 0, NULL) == -1);
    assert (c_regex_match_info_fetch_named (NULL, (CStringView){NULL, 0}, NULL) == -1);
    assert (c_regex_match_info_fetch_all (NULL, NULL, NULL) == -1);
    assert (c_regex_escape_string ((CStringView){NULL, 0}, NULL) == -1);
    return 0;
}
