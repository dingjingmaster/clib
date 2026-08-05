#include <clib/string-view.h>
#include <clib/variant-dict.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    CVariantDict* dict = c_variant_dict_new (NULL);
    CVariant*     one = c_variant_new_int64 (1);
    CVariant*     two = c_variant_new_int64 (2);
    CVariant*     value = NULL;
    CVariant*     result;

    assert (dict != NULL && one != NULL && two != NULL);
    assert (c_variant_dict_insert (dict, c_string_view_from_cstr ("one"), one) == 0);
    assert (c_variant_dict_contains (dict, c_string_view_from_cstr ("one")));
    assert (c_variant_dict_lookup (dict, c_string_view_from_cstr ("one"), &value) == 0);
    assert (value != NULL && c_variant_equal (value, one));
    c_variant_unref (value);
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
    errno = 0;
    assert (c_variant_lookup_value (result, c_string_view_from_cstr ("one"), "s") == NULL && errno == EINVAL);
    errno = 0;
    assert (c_variant_lookup_value (result, c_string_view_from_cstr ("missing"), NULL) == NULL && errno == ENOENT);
    assert (!c_variant_dict_contains (dict, c_string_view_from_cstr ("one")));
    c_variant_unref (result);
    c_variant_dict_free (dict);
    c_variant_unref (one);
    c_variant_unref (two);
    return 0;
}
