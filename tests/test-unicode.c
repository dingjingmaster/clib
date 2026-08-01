#include <clib/unicode.h>

#include <assert.h>

int main (void)
{
    assert (c_unicode_is_scalar (0));
    assert (c_unicode_is_scalar (0x10ffff));
    assert (!c_unicode_is_scalar (0xd800));
    assert (!c_unicode_is_scalar (0x110000));
    assert (c_unicode_is_noncharacter (0xfdd0));
    assert (c_unicode_is_noncharacter (0x10ffff));
    assert (!c_unicode_is_noncharacter (0x10fffd));
    assert (!c_unicode_is_noncharacter (0x110000));
    assert (!c_unicode_is_noncharacter (UINT32_MAX));
    assert (c_unicode_is_whitespace (' '));
    assert (c_unicode_is_whitespace (0x2003));
    assert (c_unicode_is_whitespace (0x3000));
    assert (!c_unicode_is_whitespace ('A'));
    assert (!c_unicode_is_whitespace (0x200b));
    assert (c_unicode_is_pattern_whitespace (0x0009));
    assert (c_unicode_is_pattern_whitespace (0x200e));
    assert (!c_unicode_is_pattern_whitespace (0x00a0));
    assert (!c_unicode_is_pattern_whitespace (0x200d));
    assert (c_unicode_is_bidi_control (0x061c));
    assert (c_unicode_is_bidi_control (0x2069));
    assert (!c_unicode_is_bidi_control (0x206a));
    assert (!c_unicode_is_bidi_control (0x200b));
    assert (c_unicode_is_deprecated (0x0149));
    assert (c_unicode_is_deprecated (0x206f));
    assert (!c_unicode_is_deprecated (0x2070));
    assert (!c_unicode_is_deprecated (0x0148));
    assert (c_unicode_is_logical_order_exception (0x0e40));
    assert (c_unicode_is_logical_order_exception (0xaabc));
    assert (!c_unicode_is_logical_order_exception (0x0e45));
    assert (!c_unicode_is_logical_order_exception (0xaabd));
    assert (c_unicode_is_prepended_concatenation_mark (0x0600));
    assert (c_unicode_is_prepended_concatenation_mark (0x110cd));
    assert (!c_unicode_is_prepended_concatenation_mark (0x0606));
    assert (!c_unicode_is_prepended_concatenation_mark (0x110ce));
    assert (c_unicode_is_hex_digit ('A'));
    assert (c_unicode_is_hex_digit ('f'));
    assert (c_unicode_is_hex_digit (0xff26));
    assert (!c_unicode_is_hex_digit ('G'));
    assert (!c_unicode_is_hex_digit (0xff27));
    assert (c_unicode_is_regional_indicator (0x1f1e6));
    assert (c_unicode_is_regional_indicator (0x1f1ff));
    assert (!c_unicode_is_regional_indicator (0x1f200));
    assert (!c_unicode_is_regional_indicator (0x1f1e5));
    assert (c_unicode_is_unified_ideograph (0x3400));
    assert (c_unicode_is_unified_ideograph (0x31350));
    assert (!c_unicode_is_unified_ideograph (0x3347a));
    assert (!c_unicode_is_unified_ideograph (0x3000));
    assert (c_unicode_is_radical (0x2e80));
    assert (c_unicode_is_radical (0x2fd5));
    assert (!c_unicode_is_radical (0x2e9a));
    assert (!c_unicode_is_radical (0x2fd6));
    assert (c_unicode_is_ideographic (0x3007));
    assert (c_unicode_is_ideographic (0x17000));
    assert (c_unicode_is_ideographic (0x33479));
    assert (!c_unicode_is_ideographic (0x3008));
    assert (!c_unicode_is_ideographic (0x3347a));
    assert (c_unicode_is_dash ('-'));
    assert (c_unicode_is_dash (0x2014));
    assert (c_unicode_is_dash (0x10ead));
    assert (!c_unicode_is_dash (0x002b));
    assert (!c_unicode_is_dash (0x2016));
    assert (c_unicode_is_control (0x0000));
    assert (c_unicode_is_control (0x009f));
    assert (!c_unicode_is_control (0x0020));
    assert (!c_unicode_is_control (0x00a0));
    assert (c_unicode_is_format (0x00ad));
    assert (c_unicode_is_format (0x202e));
    assert (c_unicode_is_format (0xfeff));
    assert (!c_unicode_is_format (0x0020));
    assert (!c_unicode_is_format (0x2065));
    assert (c_unicode_is_private_use (0xe000));
    assert (c_unicode_is_private_use (0x100000));
    assert (c_unicode_is_private_use (0x10fffd));
    assert (!c_unicode_is_private_use (0xf8ff + 1));
    {
        uint32_t value = 99;

        assert (c_unicode_get_digit_value ('7', &value) && value == 7);
        assert (c_unicode_get_digit_value (0x0665, &value) && value == 5);
        assert (c_unicode_get_digit_value (0x1d7cf, &value) && value == 1);
        assert (!c_unicode_get_digit_value ('A', &value) && value == 1);
    }
    assert (c_unicode_is_line_break (0x000a));
    assert (c_unicode_is_line_break (0x0085));
    assert (c_unicode_is_line_break (0x2029));
    assert (!c_unicode_is_line_break (0x0020));
    assert (!c_unicode_is_line_break (0x0009));
    assert (c_unicode_is_variation_selector (0xfe00));
    assert (c_unicode_is_variation_selector (0xe01ef));
    assert (!c_unicode_is_variation_selector (0xfdff));
    assert (!c_unicode_is_variation_selector (0xe01f0));
    assert (c_unicode_is_join_control (0x200c));
    assert (c_unicode_is_join_control (0x200d));
    assert (!c_unicode_is_join_control (0x200b));
    assert (c_unicode_is_default_ignorable (0x00ad));
    assert (c_unicode_is_default_ignorable (0xe01ef));
    assert (!c_unicode_is_default_ignorable (0x0041));
    assert (!c_unicode_is_default_ignorable (0xe0fff + 1));
    return 0;
}
