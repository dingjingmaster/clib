#include <clib/bytes.h>
#include <clib/memory.h>
#include <clib/string.h>
#include <clib/variant-serialize.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

static void check_roundtrip (CVariant* value)
{
    char*          textData;
    unsigned char* binaryData;
    size_t         textSize;
    size_t         binarySize;
    size_t         errorOffset;
    CVariant*      textValue;
    CVariant*      binaryValue;

    assert (c_variant_to_text (value, &textData, &textSize) == 0);
    assert (c_variant_to_binary (value, &binaryData, &binarySize) == 0);
    textValue = c_variant_from_text (c_string_view_from_data (textData, textSize), &errorOffset);
    binaryValue = c_variant_from_binary (c_string_view_from_data ((const char*)binaryData, binarySize), &errorOffset);
    assert (textValue != NULL && binaryValue != NULL);
    assert (c_variant_type (textValue) == c_variant_type (value));
    assert (c_variant_type (binaryValue) == c_variant_type (value));
    c_variant_unref (textValue);
    c_variant_unref (binaryValue);
    c_free (textData);
    c_free (binaryData);
}

int main (void)
{
    CVariant*      booleanValue = c_variant_new_boolean (true);
    CVariant*      integerValue = c_variant_new_int64 (INT64_MIN);
    CVariant*      doubleValue = c_variant_new_double (3.5);
    CVariant*      unsignedValue = c_variant_new_uint64 (UINT64_MAX);
    CVariant*      stringValue = c_variant_new_string (c_string_view_from_cstr ("a:b\n"));
    CVariant*      byteValue = c_variant_new_byte (255);
    CVariant*      int16Value = c_variant_new_int16 (-16);
    CVariant*      uint16Value = c_variant_new_uint16 (16000);
    CVariant*      int32Value = c_variant_new_int32 (-32000);
    CVariant*      uint32Value = c_variant_new_uint32 (32000);
    CVariant*      handleValue = c_variant_new_handle (42);
    CVariant*      pathValue = c_variant_new_object_path (c_string_view_from_cstr ("/org/example/Test"));
    CVariant*      signatureValue = c_variant_new_signature (c_string_view_from_cstr ("a{sv}"));
    CVariant*      maybeValue = c_variant_new_maybe (integerValue);
    CVariant*      emptyMaybe = c_variant_new_maybe_empty (C_VARIANT_TYPE_STRING);
    CVariant*      variantValue = c_variant_new_variant (stringValue);
    CVariant*      children[] = {booleanValue, integerValue, unsignedValue, stringValue};
    CVariant*      tuple = c_variant_new_tuple (children, 4);
    CVariant*      arrayChildren[] = {booleanValue, c_variant_new_boolean (false)};
    CVariant*      array = c_variant_new_array (arrayChildren, 2);
    CVariant*      entry = c_variant_new_dict_entry (stringValue, integerValue);
    CVariant*      dictionary = c_variant_new_dictionary (&entry, 1);
    CVariant*      emptyDictionary = c_variant_new_empty_dictionary (C_VARIANT_TYPE_STRING, C_VARIANT_TYPE_INT64);
    CVariant*      fixedArray = c_variant_new_fixed_array (arrayChildren, 2, C_VARIANT_TYPE_BOOLEAN);
    char*          textData;
    size_t         textSize;
    size_t         errorOffset;
    CVariant*      parsed;
    CVariant*      formatted;
    unsigned char* rawData = NULL;
    size_t         rawSize = 0;
    size_t         reportedSize = 0;
    const void*    borrowedData;
    unsigned char* storedData;
    CBytes*        rawBytes;
    CVariant*      bytesValue;
    CBytes*        valueBytes;
    CVariant*      swapped;
    CString*       printedString;
    CString*       appendedString;
    uint16_t       swappedUint16 = 0;
    int64_t        formattedInteger = 0;
    CStringView    formattedString = {NULL, 0};

    assert (booleanValue != NULL && doubleValue != NULL && integerValue != NULL && unsignedValue != NULL &&
            stringValue != NULL && byteValue != NULL && int16Value != NULL && uint16Value != NULL &&
            int32Value != NULL && uint32Value != NULL && handleValue != NULL && pathValue != NULL &&
            signatureValue != NULL && maybeValue != NULL && emptyMaybe != NULL && variantValue != NULL &&
            tuple != NULL && array != NULL && entry != NULL && dictionary != NULL && emptyDictionary != NULL &&
            fixedArray != NULL);
    check_roundtrip (booleanValue);
    check_roundtrip (integerValue);
    check_roundtrip (doubleValue);
    check_roundtrip (unsignedValue);
    check_roundtrip (stringValue);
    check_roundtrip (byteValue);
    check_roundtrip (int16Value);
    check_roundtrip (uint16Value);
    check_roundtrip (int32Value);
    check_roundtrip (uint32Value);
    check_roundtrip (handleValue);
    check_roundtrip (pathValue);
    check_roundtrip (signatureValue);
    check_roundtrip (maybeValue);
    check_roundtrip (emptyMaybe);
    check_roundtrip (variantValue);
    check_roundtrip (tuple);
    check_roundtrip (array);
    check_roundtrip (entry);
    check_roundtrip (dictionary);
    check_roundtrip (emptyDictionary);
    check_roundtrip (fixedArray);
    assert (c_variant_to_text (tuple, &textData, &textSize) == 0);
    assert (strcmp (textData, "t4{b1i-9223372036854775808u18446744073709551615s4:a:b\n}") == 0);
    printedString = c_variant_print_string (tuple, NULL);
    assert (printedString != NULL && strcmp (c_string_data (printedString), textData) == 0);
    appendedString = c_string_new ("prefix:");
    assert (appendedString != NULL);
    assert (c_variant_print_string (tuple, appendedString) == appendedString &&
            strcmp (c_string_data (appendedString),
                    "prefix:t4{b1i-9223372036854775808u18446744073709551615s4:a:b\n}") == 0);
    c_string_free (printedString);
    c_string_free (appendedString);
    parsed = c_variant_from_text (c_string_view_from_cstr ("s3:ab"), &errorOffset);
    assert (parsed == NULL && errorOffset == 3);
    parsed = c_variant_parse_text_typed (C_VARIANT_TYPE_INT64, c_string_view_from_cstr ("i7"), &errorOffset);
    assert (parsed != NULL && c_variant_type (parsed) == C_VARIANT_TYPE_INT64);
    c_variant_unref (parsed);
    parsed = c_variant_parse_text_typed (C_VARIANT_TYPE_INT64, c_string_view_from_cstr (" \t\n i7 \r\n"), &errorOffset);
    assert (parsed != NULL && c_variant_get_int64 (parsed, &formattedInteger) == 0 && formattedInteger == 7);
    c_variant_unref (parsed);
    parsed = c_variant_parse_text_typed (C_VARIANT_TYPE_STRING, c_string_view_from_cstr ("i7"), &errorOffset);
    assert (parsed == NULL && errno == EINVAL);
    parsed = c_variant_from_binary (c_string_view_from_cstr ("CVB1B2"), &errorOffset);
    assert (parsed == NULL && errorOffset == 6);
    formatted = c_variant_new_format ("x", (int64_t)42);
    assert (formatted != NULL && c_variant_get_format (formatted, "x", &formattedInteger) == 0 &&
            formattedInteger == 42);
    c_variant_unref (formatted);
    formatted = c_variant_new_format ("s", "format");
    assert (formatted != NULL && c_variant_get_format (formatted, "s", &formattedString) == 0 &&
            formattedString.size == 6 && memcmp (formattedString.data, "format", 6) == 0);
    assert (c_variant_get_format (formatted, "x", &formattedInteger) == -1 && errno == EINVAL &&
            formattedInteger == 42);
    c_variant_unref (formatted);
    formatted = c_variant_new_parsed ("s%u:%s", 5u, "hello");
    assert (formatted != NULL && c_variant_get_format (formatted, "s", &formattedString) == 0 &&
            formattedString.size == 5 && memcmp (formattedString.data, "hello", 5) == 0);
    c_variant_unref (formatted);
    formatted = c_variant_parse_text (c_string_view_from_cstr ("i7"), &errorOffset);
    assert (formatted != NULL);
    assert (c_variant_dup_data (formatted, &rawData, &rawSize) == 0 && rawData != NULL && rawSize != 0);
    assert (c_variant_get_size (formatted, &reportedSize) == 0 && reportedSize == rawSize);
    borrowedData = c_variant_get_data (formatted);
    assert (borrowedData != NULL && memcmp (borrowedData, rawData, rawSize) == 0);
    storedData = c_malloc (rawSize);
    assert (storedData != NULL);
    assert (c_variant_store (formatted, storedData, rawSize) == 0 && memcmp (storedData, rawData, rawSize) == 0);
    c_free (storedData);
    assert (c_variant_get_data_as_bytes (formatted, &valueBytes) == 0 && valueBytes != NULL &&
            c_bytes_size (valueBytes) == rawSize && memcmp (c_bytes_data (valueBytes), rawData, rawSize) == 0);
    c_bytes_unref (valueBytes);
    rawBytes = c_bytes_new (rawData, rawSize);
    assert (rawBytes != NULL);
    bytesValue = c_variant_new_from_bytes (rawBytes, &errorOffset);
    assert (bytesValue != NULL && c_variant_type (bytesValue) == C_VARIANT_TYPE_INT64);
    c_bytes_unref (rawBytes);
    c_variant_unref (formatted);
    formatted = c_variant_new_from_data (c_string_view_from_data ((const char*)rawData, rawSize), &errorOffset);
    assert (formatted != NULL);
    c_free (rawData);
    c_variant_unref (bytesValue);
    c_free (textData);
    swapped = c_variant_byteswap (uint16Value);
    assert (swapped != NULL);
    assert (c_variant_get_uint16 (swapped, &swappedUint16) == 0 && swappedUint16 == 0x803e);
    c_variant_unref (swapped);
    c_variant_unref (formatted);
    c_variant_unref (tuple);
    c_variant_unref (array);
    c_variant_unref (booleanValue);
    c_variant_unref (integerValue);
    c_variant_unref (doubleValue);
    c_variant_unref (unsignedValue);
    c_variant_unref (stringValue);
    c_variant_unref (byteValue);
    c_variant_unref (int16Value);
    c_variant_unref (uint16Value);
    c_variant_unref (int32Value);
    c_variant_unref (uint32Value);
    c_variant_unref (handleValue);
    c_variant_unref (pathValue);
    c_variant_unref (signatureValue);
    c_variant_unref (maybeValue);
    c_variant_unref (emptyMaybe);
    c_variant_unref (variantValue);
    c_variant_unref (arrayChildren[1]);
    c_variant_unref (entry);
    c_variant_unref (dictionary);
    c_variant_unref (emptyDictionary);
    c_variant_unref (fixedArray);
    return 0;
}
