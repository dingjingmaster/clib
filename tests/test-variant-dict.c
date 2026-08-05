#include <clib/string-view.h>
#include <clib/variant-dict.h>

#include <assert.h>
#include <errno.h>
#include <stdarg.h>

static int variant_dict_lookup_va_helper (CVariantDict* dict, const char* key, const char* format, ...)
{
    int     result;
    va_list arguments;

    va_start (arguments, format);
    result = c_variant_dict_lookup_va (dict, c_string_view_from_cstr (key), format, &arguments);
    va_end (arguments);
    return result;
}

static int variant_lookup_va_helper (CVariant* variant, const char* key, const char* format, ...)
{
    int     result;
    va_list arguments;

    va_start (arguments, format);
    result = c_variant_lookup_va (variant, c_string_view_from_cstr (key), format, &arguments);
    va_end (arguments);
    return result;
}

int main (void)
{
    CVariantDict* dict = c_variant_dict_new (NULL);
    CVariant*     one = c_variant_new_int64 (1);
    CVariant*     two = c_variant_new_int64 (2);
    CVariant*     value = NULL;
    CVariant*     result;
    CStringView   text = {NULL, 0};
    int32_t       count = 0;
    int64_t       number = 0;

    assert (dict != NULL && one != NULL && two != NULL);
    assert (c_variant_dict_insert (dict, c_string_view_from_cstr ("one"), one) == 0);
    assert (c_variant_dict_insert_value (dict, c_string_view_from_cstr ("value"), one) == 0);
    assert (c_variant_dict_insert_format (dict, c_string_view_from_cstr ("tuple"), "(is)", 7, "seven") == 0);
    assert (c_variant_dict_insert_va (dict, c_string_view_from_cstr ("va"), "x", NULL) == -1 && errno == EINVAL);
    assert (c_variant_dict_contains (dict, c_string_view_from_cstr ("one")));
    assert (c_variant_dict_lookup (dict, c_string_view_from_cstr ("one"), &value) == 0);
    assert (value != NULL && c_variant_equal (value, one));
    c_variant_unref (value);
    assert (c_variant_dict_lookup_format (dict, c_string_view_from_cstr ("tuple"), "(is)", &count, &text) == 0 &&
            count == 7 && text.size == 5 && text.data != NULL);
    assert (variant_dict_lookup_va_helper (dict, "one", "x", &number) == 0 && number == 1);
    errno = 0;
    assert (c_variant_dict_lookup_format (dict, c_string_view_from_cstr ("missing"), "x", &number) == -1 &&
            errno == ENOENT);
    errno = 0;
    assert (c_variant_dict_lookup_format (dict, c_string_view_from_cstr ("tuple"), "x", &number) == -1 &&
            errno == EINVAL);
    assert (c_variant_dict_insert (dict, c_string_view_from_cstr ("one"), two) == 0);
    assert (c_variant_dict_remove (dict, c_string_view_from_cstr ("one")));
    errno = 0;
    assert (c_variant_dict_lookup (dict, c_string_view_from_cstr ("one"), &value) == -1 && errno == ENOENT);
    assert (c_variant_dict_insert (dict, c_string_view_from_cstr ("one"), one) == 0);
    result = c_variant_dict_end (dict);
    assert (result != NULL && c_variant_type (result) == C_VARIANT_TYPE_DICTIONARY);
    value = c_variant_lookup_value (result, c_string_view_from_cstr ("one"), "x");
    assert (value != NULL && c_variant_equal (value, one));
    c_variant_unref (value);
    assert (c_variant_lookup (result, c_string_view_from_cstr ("tuple"), "(is)", &count, &text) && count == 7 &&
            text.size == 5 && text.data != NULL);
    assert (variant_lookup_va_helper (result, "value", "x", &number) == 0 && number == 1);
    {
        CVariantDict* imported = c_variant_dict_new (result);

        assert (imported != NULL);
        assert (c_variant_dict_lookup_format (imported, c_string_view_from_cstr ("value"), "x", &number) == 0 &&
                number == 1);
        c_variant_dict_free (imported);
    }
    errno = 0;
    assert (c_variant_lookup_value (result, c_string_view_from_cstr ("one"), "s") == NULL && errno == EINVAL);
    assert (!c_variant_lookup (result, c_string_view_from_cstr ("one"), "s", &text) && errno == EINVAL);
    errno = 0;
    assert (c_variant_lookup_value (result, c_string_view_from_cstr ("missing"), NULL) == NULL && errno == ENOENT);
    assert (!c_variant_dict_contains (dict, c_string_view_from_cstr ("one")));
    c_variant_unref (result);
    c_variant_dict_free (dict);
    c_variant_unref (one);
    c_variant_unref (two);
    return 0;
}
