#include <clib/variant.h>

#include <assert.h>
#include <string.h>

int main (void)
{
    CVariant*   booleanValue = c_variant_new_boolean (true);
    CVariant*   integerValue = c_variant_new_int64 (-7);
    CVariant*   stringValue = c_variant_new_string (c_string_view_from_cstr ("hello"));
    bool        booleanResult;
    int64_t     integerResult;
    CStringView stringResult;
    assert (booleanValue != NULL && integerValue != NULL && stringValue != NULL);
    assert (c_variant_get_boolean (booleanValue, &booleanResult) == 0 && booleanResult);
    assert (c_variant_get_int64 (integerValue, &integerResult) == 0 && integerResult == -7);
    assert (c_variant_get_string (stringValue, &stringResult) == 0 && stringResult.size == 5 &&
            strcmp (stringResult.data, "hello") == 0);
    assert (c_variant_ref (stringValue) == stringValue);
    c_variant_unref (booleanValue);
    c_variant_unref (integerValue);
    c_variant_unref (stringValue);
    c_variant_unref (stringValue);
    return 0;
}
