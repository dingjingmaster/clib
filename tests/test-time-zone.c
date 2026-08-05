#include <clib/time-zone.h>

#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

int main (void)
{
    CTimeZone       timezone;
    int32_t         offset;
    int32_t         offsets[16];
    int32_t         oldOffset;
    int32_t         newOffset;
    int64_t         transition;
    int64_t         intervalStart;
    int64_t         intervalEnd;
    size_t          transitionCount;
    bool            isDst;
    const char*     abbreviation;
    CTimeZoneRules* rules = c_timezone_rules_new ("America/New_York");
    CTimeZoneRules* fixedRules;

    errno = 0;
    assert (c_timezone_rules_new (NULL) == NULL && errno == EINVAL);
    assert (c_timezone_init_utc (&timezone) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0 && offset == 0);
    assert (c_timezone_init_fixed (&timezone, 19800) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0 && offset == 19800);
    assert (c_timezone_init_fixed (&timezone, -86400) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0 && offset == -86400);
    assert (c_timezone_init_fixed (&timezone, 86400) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0 && offset == 86400);
    assert (c_timezone_init_fixed (&timezone, 19800) == 0);
    {
        CTimeZone same;

        assert (c_timezone_init_fixed (&same, 19800) == 0);
        assert (c_timezone_equal (&timezone, &same));
        assert (c_timezone_hash (&timezone) == c_timezone_hash (&same));
        assert (c_timezone_init_utc (&same) == 0);
        assert (!c_timezone_equal (&timezone, &same));
        errno = 0;
        assert (!c_timezone_equal (NULL, &same) && errno == EINVAL);
        errno = 0;
        assert (c_timezone_hash (NULL) == 0 && errno == EINVAL);
    }
    errno = 0;
    assert (c_timezone_get_offset (&timezone, NULL) == -1 && errno == EINVAL);
    assert (c_timezone_init_fixed (&timezone, 86401) == -1);
    assert (c_timezone_init_current (&timezone) == 0);
    assert (c_timezone_get_offset (&timezone, &offset) == 0);
    assert (offset >= -86400 && offset <= 86400);
    assert (rules != NULL);
    fixedRules = c_timezone_rules_new_identifier ("America/New_York");
    assert (fixedRules != NULL);
    c_timezone_rules_free (fixedRules);
    fixedRules = c_timezone_rules_new_offset (19800);
    assert (fixedRules != NULL && strcmp (c_timezone_rules_get_identifier (fixedRules), "UTC+05:30") == 0);
    assert (c_timezone_rules_get_offset (fixedRules, 0, &offset, &isDst) == 0 && offset == 19800 && !isDst);
    c_timezone_rules_free (fixedRules);
    fixedRules = c_timezone_rules_new_utc ();
    assert (fixedRules != NULL && c_timezone_rules_get_offset (fixedRules, 0, &offset, &isDst) == 0 && offset == 0);
    c_timezone_rules_free (fixedRules);
    fixedRules = c_timezone_rules_new_local ();
    assert (fixedRules != NULL || errno == ENOTSUP);
    if (fixedRules != NULL)
        c_timezone_rules_free (fixedRules);
    assert (c_timezone_rules_ref (rules) == rules);
    assert (c_timezone_rules_get_identifier (rules) != NULL);
    assert (strcmp (c_timezone_rules_get_identifier (rules), "America/New_York") == 0);
    assert (c_timezone_rules_get_offset (rules, 1577836800, &offset, &isDst) == 0 && offset == -18000 && !isDst);
    assert (c_timezone_rules_get_offset (rules, 1593561600, &offset, &isDst) == 0 && offset == -14400 && isDst);
    offset = 123;
    errno = 0;
    assert (c_timezone_rules_get_offset (rules, 1577836800, &offset, NULL) == -1 && errno == EINVAL && offset == 123);
    assert (c_timezone_rules_is_daylight_savings (rules, 1593561600, &isDst) == 0 && isDst);
    assert (c_timezone_rules_get_interval (rules, 1577836800, &intervalStart, &intervalEnd, &offset, &isDst) == 0 &&
            intervalStart < 1577836800 && 1577836800 < intervalEnd && offset == -18000 && !isDst);
    intervalStart = 11;
    intervalEnd = 22;
    offset = 33;
    isDst = true;
    errno = 0;
    assert (c_timezone_rules_get_interval (rules, 1577836800, NULL, &intervalEnd, &offset, &isDst) == -1 &&
            errno == EINVAL && intervalEnd == 22 && offset == 33 && isDst);
    assert (c_timezone_rules_get_transition_count (rules, &transitionCount) == 0 && transitionCount > 0);
    assert (c_timezone_rules_get_transition (rules, 0, &transition, &oldOffset, &newOffset, &isDst) == 0);
    assert (c_timezone_rules_get_next_transition (rules, INT64_MIN, &intervalStart, &offset, &newOffset, &isDst) == 0 &&
            transition == intervalStart);
    errno = 0;
    transition = INT64_C (11);
    oldOffset = 22;
    newOffset = 33;
    isDst = true;
    assert (c_timezone_rules_get_transition (rules, transitionCount, &transition, &oldOffset, &newOffset, &isDst) ==
                -1 &&
            errno == ERANGE && transition == INT64_C (11) && oldOffset == 22 && newOffset == 33 && isDst);
    assert (c_timezone_rules_get_abbreviation (rules, 1593561600, &abbreviation) == 0 &&
            strcmp (abbreviation, "EDT") == 0);
    errno = 0;
    assert (c_timezone_rules_get_abbreviation (rules, 1593561600, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_timezone_rules_is_daylight_savings (rules, 1593561600, NULL) == -1 && errno == EINVAL);
    assert (c_timezone_rules_get_next_transition (rules, 1577836800, &transition, &oldOffset, &newOffset, &isDst) == 0);
    assert (transition > 1577836800 && oldOffset == -18000 && newOffset == -14400 && isDst);
    oldOffset = 22;
    newOffset = 33;
    isDst = true;
    errno = 0;
    assert (c_timezone_rules_get_transition (rules, 0, NULL, &oldOffset, &newOffset, &isDst) == -1 &&
            errno == EINVAL && oldOffset == 22 && newOffset == 33 && isDst);
    offset = 22;
    newOffset = 33;
    isDst = true;
    errno = 0;
    assert (c_timezone_rules_get_next_transition (rules, INT64_MIN, NULL, &offset, &newOffset, &isDst) == -1 &&
            errno == EINVAL && offset == 22 && newOffset == 33 && isDst);
    {
        int64_t firstTransition = transition;

        assert (c_timezone_rules_get_next_transition (rules, firstTransition, &transition, &oldOffset, &newOffset,
                                                      &isDst) == 0);
        assert (transition > firstTransition);
        assert (c_timezone_rules_get_previous_transition (rules, firstTransition, &transition, &oldOffset, &newOffset,
                                                          &isDst) == 0);
        assert (transition < firstTransition);
    }
    assert (c_timezone_rules_get_previous_transition (rules, 1593561600, &transition, &oldOffset, &newOffset, &isDst) ==
            0);
    assert (transition < 1593561600 && oldOffset == -18000 && newOffset == -14400 && isDst);
    oldOffset = 22;
    newOffset = 33;
    isDst = true;
    errno = 0;
    assert (c_timezone_rules_get_previous_transition (rules, 1593561600, NULL, &oldOffset, &newOffset, &isDst) == -1 &&
            errno == EINVAL && oldOffset == 22 && newOffset == 33 && isDst);
    assert (c_timezone_rules_get_previous_transition (rules, INT64_MIN, &transition, &oldOffset, &newOffset, &isDst) ==
                -1 &&
            errno == ENOENT);
    {
        size_t count;
        size_t required;
        errno = 0;
        assert (c_timezone_rules_get_transition_count (rules, NULL) == -1 && errno == EINVAL);
        errno = 0;
        assert (c_timezone_rules_get_offsets (rules, NULL, 0, NULL) == -1 && errno == EINVAL);
        errno = 0;
        assert (c_timezone_rules_get_offsets (rules, NULL, 0, &required) == -1 && errno == ERANGE && required >= 2);
        assert (c_timezone_rules_get_offsets (rules, offsets, 1, &count) == -1 && errno == ERANGE && count == required);
        assert (required <= sizeof (offsets) / sizeof (offsets[0]));
        assert (c_timezone_rules_get_offsets (rules, offsets, required, &count) == 0 && count == required);
        for (size_t index = 0; index < count; ++index)
            for (size_t previous = 0; previous < index; ++previous)
                assert (offsets[index] != offsets[previous]);
    }
    c_timezone_rules_free (rules);
    c_timezone_rules_unref (rules);
    return 0;
}
