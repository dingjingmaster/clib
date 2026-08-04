#include <clib/memory.h>
#include <clib/variant.h>

#include <assert.h>
#include <clib/variant-serialize.h>
#include <string.h>

int main (void)
{
    CVariant*    booleanValue = c_variant_new_boolean (true);
    CVariant*    doubleValue = c_variant_new_double (3.5);
    CVariant*    integerValue = c_variant_new_int64 (-7);
    CVariant*    stringValue = c_variant_new_string (c_string_view_from_cstr ("hello"));
    CVariant*    byteValue = c_variant_new_byte (255);
    CVariant*    int16Value = c_variant_new_int16 (-16);
    CVariant*    uint32Value = c_variant_new_uint32 (32);
    CVariant*    pathValue = c_variant_new_object_path (c_string_view_from_cstr ("/org/example/Test"));
    CVariant*    signatureValue = c_variant_new_signature (c_string_view_from_cstr ("a{sv}"));
    CVariant*    maybeValue = c_variant_new_maybe (integerValue);
    CVariant*    emptyMaybe = c_variant_new_maybe_empty (C_VARIANT_TYPE_STRING);
    CVariant*    variantValue = c_variant_new_variant (stringValue);
    CVariant*    entryValue = c_variant_new_dict_entry (stringValue, integerValue);
    CVariant*    dictionary;
    CVariant*    emptyDictionary = c_variant_new_empty_dictionary (C_VARIANT_TYPE_STRING, C_VARIANT_TYPE_INT64);
    CVariant*    fixedArray;
    CVariant*    children[] = {booleanValue, integerValue};
    CVariant*    tuple = c_variant_new_tuple (children, 2);
    CVariant*    array = c_variant_new_array (children, 2);
    CVariant*    child;
    CVariant*    nested;
    CVariant*    key;
    CVariant*    value;
    size_t       childCount;
    bool         booleanResult;
    double       doubleResult;
    int64_t      integerResult;
    CStringView  stringResult;
    CStringView  pathResult;
    CStringView  signatureResult;
    uint8_t      byteResult;
    int16_t      int16Result;
    uint32_t     uint32Result;
    CVariantType childType;
    CVariantType elementType;
    int          compareResult;
    char*        printed;
    size_t       printedSize;
    size_t       index;
    assert (booleanValue != NULL && doubleValue != NULL && integerValue != NULL && stringValue != NULL &&
            byteValue != NULL && int16Value != NULL && uint32Value != NULL && pathValue != NULL &&
            signatureValue != NULL && maybeValue != NULL && emptyMaybe != NULL && variantValue != NULL &&
            tuple != NULL && entryValue != NULL && emptyDictionary != NULL && array == NULL);
    c_variant_unref (tuple);
    children[1] = booleanValue;
    tuple = c_variant_new_tuple (children, 2);
    array = c_variant_new_array (children, 2);
    dictionary = c_variant_new_dictionary (&entryValue, 1);
    fixedArray = c_variant_new_fixed_array (children, 2, C_VARIANT_TYPE_BOOLEAN);
    assert (tuple != NULL && array != NULL && dictionary != NULL && fixedArray != NULL);
    assert (c_variant_get_boolean (booleanValue, &booleanResult) == 0 && booleanResult);
    assert (c_variant_get_double (doubleValue, &doubleResult) == 0 && doubleResult == 3.5);
    assert (c_variant_get_int64 (integerValue, &integerResult) == 0 && integerResult == -7);
    assert (c_variant_get_byte (byteValue, &byteResult) == 0 && byteResult == 255);
    assert (c_variant_get_int16 (int16Value, &int16Result) == 0 && int16Result == -16);
    assert (c_variant_get_uint32 (uint32Value, &uint32Result) == 0 && uint32Result == 32);
    assert (c_variant_get_object_path (pathValue, &pathResult) == 0 && pathResult.size == 17);
    assert (c_variant_get_signature (signatureValue, &signatureResult) == 0 && signatureResult.size == 5);
    assert (c_variant_get_maybe (maybeValue, &child) == 0 && c_variant_type (child) == C_VARIANT_TYPE_INT64);
    c_variant_unref (child);
    assert (c_variant_get_maybe (emptyMaybe, &child) == 0 && child == NULL);
    assert (c_variant_get_maybe_child_type (emptyMaybe, &childType) == 0 && childType == C_VARIANT_TYPE_STRING);
    assert (c_variant_get_variant (variantValue, &child) == 0 && c_variant_type (child) == C_VARIANT_TYPE_STRING);
    c_variant_unref (child);
    assert (c_variant_n_children (emptyMaybe, &childCount) == 0 && childCount == 0);
    assert (c_variant_n_children (variantValue, &childCount) == 0 && childCount == 1);
    assert (c_variant_get_dict_entry (entryValue, &key, &value) == 0 && c_variant_type (key) == C_VARIANT_TYPE_STRING &&
            c_variant_type (value) == C_VARIANT_TYPE_INT64);
    c_variant_unref (key);
    c_variant_unref (value);
    assert (c_variant_get_dictionary_types (dictionary, &childType, &elementType) == 0 &&
            childType == C_VARIANT_TYPE_STRING && elementType == C_VARIANT_TYPE_INT64);
    assert (c_variant_get_fixed_array_element_type (fixedArray, &elementType) == 0 &&
            elementType == C_VARIANT_TYPE_BOOLEAN);
    assert (c_variant_get_array_element_type (array, &elementType) == 0 && elementType == C_VARIANT_TYPE_BOOLEAN);
    assert (c_variant_dictionary_lookup (dictionary, stringValue, &value) == 0 && value == integerValue);
    c_variant_unref (value);
    assert (c_variant_dictionary_lookup (dictionary, pathValue, &value) == -1 && value == NULL);
    assert (c_variant_is_normal_form (dictionary));
    assert (c_variant_is_container (dictionary) && c_variant_is_container (maybeValue) &&
            !c_variant_is_container (integerValue));
    assert (c_variant_is_of_type (dictionary, "a{sx}") && c_variant_is_of_type (integerValue, "x") &&
            !c_variant_is_of_type (integerValue, "u") && !c_variant_is_of_type (integerValue, "invalid"));
    assert (c_variant_equal (integerValue, integerValue) &&
            c_variant_hash (integerValue) == c_variant_hash (integerValue));
    assert (c_variant_compare (integerValue, doubleValue, &compareResult) == -1);
    assert (c_variant_compare (integerValue, integerValue, &compareResult) == 0 && compareResult == 0);
    assert (c_variant_print (integerValue, &printed, &printedSize) == 0 && printedSize != 0);
    c_free (printed);
    nested = integerValue;
    for (index = 0; index != 64; ++index) {
        CVariant* wrapped = c_variant_new_variant (nested);
        if (index != 0)
            c_variant_unref (nested);
        assert (wrapped != NULL);
        nested = wrapped;
    }
    assert (c_variant_new_variant (nested) == NULL);
    c_variant_unref (nested);
    assert (c_variant_new_object_path (c_string_view_from_cstr ("not/path")) == NULL);
    assert (c_variant_new_signature (c_string_view_from_cstr ("a{")) == NULL);
    assert (c_variant_get_string (stringValue, &stringResult) == 0 && stringResult.size == 5 &&
            strcmp (stringResult.data, "hello") == 0);
    printed = c_variant_dup_type_signature (dictionary);
    assert (printed != NULL && strcmp (printed, "a{sx}") == 0);
    c_free (printed);
    assert (c_variant_n_children (tuple, &childCount) == 0 && childCount == 2);
    assert (c_variant_get_child_type (tuple, 1, &childType) == 0 && childType == C_VARIANT_TYPE_BOOLEAN);
    assert (c_variant_get_child (tuple, 1, &child) == 0 && c_variant_type (child) == C_VARIANT_TYPE_BOOLEAN);
    c_variant_unref (child);
    assert (c_variant_ref (stringValue) == stringValue);
    c_variant_unref (booleanValue);
    c_variant_unref (doubleValue);
    c_variant_unref (integerValue);
    c_variant_unref (stringValue);
    c_variant_unref (byteValue);
    c_variant_unref (int16Value);
    c_variant_unref (uint32Value);
    c_variant_unref (pathValue);
    c_variant_unref (signatureValue);
    c_variant_unref (maybeValue);
    c_variant_unref (emptyMaybe);
    c_variant_unref (variantValue);
    c_variant_unref (entryValue);
    c_variant_unref (dictionary);
    c_variant_unref (emptyDictionary);
    c_variant_unref (fixedArray);
    c_variant_unref (tuple);
    c_variant_unref (array);
    c_variant_unref (stringValue);
    return 0;
}
