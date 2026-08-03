#include <clib/memory.h>
#include <clib/variant-type.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

int main (void)
{
    CVariantTypeSpec*       tuple = c_variant_type_spec_new ("(bxs)");
    CVariantTypeSpec*       array = c_variant_type_spec_new ("a(bxs)");
    CVariantTypeSpec*       dictionary = c_variant_type_spec_new ("a{sv}");
    CVariantTypeSpec*       stringType = c_variant_type_spec_new ("s");
    CVariantTypeSpec*       variantType = c_variant_type_spec_new ("v");
    CVariantTypeSpec*       entryType = c_variant_type_spec_new ("{sv}");
    CVariantTypeSpec*       child;
    CVariantTypeSpec*       next;
    CVariantTypeSpec*       constructed;
    const CVariantTypeSpec* items[2];
    const char*             end = NULL;
    char*                   copied;

    if (tuple == NULL || array == NULL || dictionary == NULL || stringType == NULL || variantType == NULL ||
        entryType == NULL || strcmp (c_variant_type_spec_get_string (tuple), "(bxs)") != 0 ||
        !c_variant_type_spec_is_container (tuple) || !c_variant_type_spec_is_container (array) ||
        !c_variant_type_spec_equal (tuple, tuple)) {
        c_variant_type_spec_free (tuple);
        c_variant_type_spec_free (array);
        c_variant_type_spec_free (dictionary);
        c_variant_type_spec_free (stringType);
        c_variant_type_spec_free (variantType);
        c_variant_type_spec_free (entryType);
        return 1;
    }

    assert (c_variant_type_string_is_valid ("a{sv}"));
    assert (!c_variant_type_string_is_valid ("a{"));
    assert (c_variant_type_string_scan ("a{sv}tail", NULL, &end) && end != NULL && strcmp (end, "tail") == 0);
    assert (c_variant_type_spec_is_definite (dictionary));
    assert (c_variant_type_spec_is_array (dictionary));
    assert (c_variant_type_spec_is_container (variantType));
    assert (c_variant_type_spec_is_basic (stringType));
    assert (c_variant_type_spec_is_variant (variantType));
    child = c_variant_type_spec_element (dictionary);
    assert (child != NULL && strcmp (c_variant_type_spec_get_string (child), "{sv}") == 0);
    c_variant_type_spec_free (child);
    child = c_variant_type_spec_first (tuple);
    assert (child != NULL && strcmp (c_variant_type_spec_get_string (child), "b") == 0);
    next = c_variant_type_spec_next (child);
    assert (next != NULL && strcmp (c_variant_type_spec_get_string (next), "x") == 0);
    c_variant_type_spec_free (next);
    c_variant_type_spec_free (child);
    assert (c_variant_type_spec_n_items (tuple) == 3);
    child = c_variant_type_spec_key (entryType);
    assert (child != NULL && strcmp (c_variant_type_spec_get_string (child), "s") == 0);
    c_variant_type_spec_free (child);
    child = c_variant_type_spec_value (entryType);
    assert (child != NULL && strcmp (c_variant_type_spec_get_string (child), "v") == 0);
    c_variant_type_spec_free (child);
    copied = c_variant_type_spec_dup_string (dictionary);
    assert (copied != NULL && strcmp (copied, "a{sv}") == 0);
    c_free (copied);
    child = c_variant_type_spec_new ("?");
    assert (child != NULL && c_variant_type_spec_is_subtype_of (stringType, child));
    c_variant_type_spec_free (child);
    items[0] = stringType;
    items[1] = variantType;
    constructed = c_variant_type_spec_new_tuple (items, 2);
    assert (constructed != NULL && strcmp (c_variant_type_spec_get_string (constructed), "(sv)") == 0);
    c_variant_type_spec_free (constructed);
    constructed = c_variant_type_spec_new_dict_entry (stringType, variantType);
    assert (constructed != NULL && strcmp (c_variant_type_spec_get_string (constructed), "{sv}") == 0);
    c_variant_type_spec_free (constructed);
    constructed = c_variant_type_spec_new_array (stringType);
    assert (constructed != NULL && strcmp (c_variant_type_spec_get_string (constructed), "as") == 0);
    c_variant_type_spec_free (constructed);

    c_variant_type_spec_free (tuple);
    c_variant_type_spec_free (array);
    c_variant_type_spec_free (dictionary);
    c_variant_type_spec_free (stringType);
    c_variant_type_spec_free (variantType);
    c_variant_type_spec_free (entryType);
    errno = 0;
    if (c_variant_type_spec_new ("a") != NULL || errno != EINVAL) {
        return 2;
    }
    errno = 0;
    if (c_variant_type_spec_new ("(bx") != NULL || errno != EINVAL) {
        return 3;
    }
    return 0;
}
