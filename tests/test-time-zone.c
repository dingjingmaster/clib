#include <clib/time-zone.h>

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

int main (void)
{
    CTimeZone       timezone;
    int32_t         offset;
    int32_t         oldOffset;
    int32_t         newOffset;
    int64_t         transition;
    bool            isDst;
    const char*     abbreviation;
    CTimeZoneRules* rules = c_timezone_rules_new ("America/New_York");

    assert (c_timezone_init_utc (&timezone) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0 && offset == 0);
    assert (c_timezone_init_fixed (&timezone, 19800) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0 && offset == 19800);
    assert (c_timezone_init_fixed (&timezone, 86401) == -1);
    assert (c_timezone_init_current (&timezone) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0);
    assert (offset >= -86400 && offset <= 86400);
    assert (rules != NULL);
    assert (c_timezone_rules_get_identifier (rules) != NULL);
    assert (strcmp (c_timezone_rules_get_identifier (rules), "America/New_York") == 0);
    assert (c_timezone_rules_get_offset (rules, 1577836800, &offset, &isDst) == 0 && offset == -18000 && !isDst);
    assert (c_timezone_rules_get_offset (rules, 1593561600, &offset, &isDst) == 0 && offset == -14400 && isDst);
    assert (c_timezone_rules_get_abbreviation (rules, 1593561600, &abbreviation) == 0 &&
            strcmp (abbreviation, "EDT") == 0);
    assert (c_timezone_rules_get_next_transition (rules, 1577836800, &transition, &oldOffset, &newOffset, &isDst) == 0);
    assert (transition > 1577836800 && oldOffset == -18000 && newOffset == -14400 && isDst);
    c_timezone_rules_free (rules);
    return 0;
}
