#include <clib/variant.h>

#include <assert.h>
#include <string.h>

int main (void)
{
    CVariant*   booleanValue = c_variant_new_boolean (true);
    CVariant*   doubleValue = c_variant_new_double (3.5);
    CVariant*   integerValue = c_variant_new_int64 (-7);
    CVariant*   stringValue = c_variant_new_string (c_string_view_from_cstr ("hello"));
    CVariant*   children[] = {booleanValue, integerValue};
    CVariant*   tuple = c_variant_new_tuple (children, 2);
    CVariant*   array = c_variant_new_array (children, 2);
    CVariant*   child;
    size_t      childCount;
    bool        booleanResult;
    double      doubleResult;
    int64_t     integerResult;
    CStringView stringResult;
    assert (booleanValue != NULL && doubleValue != NULL && integerValue != NULL && stringValue != NULL &&
            tuple != NULL && array == NULL);
    c_variant_unref (tuple);
    children[1] = booleanValue;
    tuple = c_variant_new_tuple (children, 2);
    array = c_variant_new_array (children, 2);
    assert (tuple != NULL && array != NULL);
    assert (c_variant_get_boolean (booleanValue, &booleanResult) == 0 && booleanResult);
    assert (c_variant_get_double (doubleValue, &doubleResult) == 0 && doubleResult == 3.5);
    assert (c_variant_get_int64 (integerValue, &integerResult) == 0 && integerResult == -7);
    assert (c_variant_get_string (stringValue, &stringResult) == 0 && stringResult.size == 5 &&
            strcmp (stringResult.data, "hello") == 0);
    assert (c_variant_n_children (tuple, &childCount) == 0 && childCount == 2);
    assert (c_variant_get_child (tuple, 1, &child) == 0 && c_variant_type (child) == C_VARIANT_TYPE_BOOLEAN);
    c_variant_unref (child);
    assert (c_variant_ref (stringValue) == stringValue);
    c_variant_unref (booleanValue);
    c_variant_unref (doubleValue);
    c_variant_unref (integerValue);
    c_variant_unref (stringValue);
    c_variant_unref (tuple);
    c_variant_unref (array);
    c_variant_unref (stringValue);
    return 0;
}
