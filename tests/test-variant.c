#include <clib/memory.h>
#include <clib/variant.h>

#include <assert.h>
#include <clib/string-util.h>
#include <clib/variant-serialize.h>
#include <errno.h>
#include <stdarg.h>
#include <string.h>

static CVariant* variant_new_va_helper (const char* format, ...)
{
    CVariant* result;
    va_list   arguments;

    va_start (arguments, format);
    result = c_variant_new_va (format, &arguments);
    va_end (arguments);
    return result;
}

static int variant_get_va_helper (const CVariant* variant, const char* format, ...)
{
    int     result;
    va_list arguments;

    va_start (arguments, format);
    result = c_variant_get_va (variant, format, &arguments);
    va_end (arguments);
    return result;
}

int main (void)
{
    CVariant*      booleanValue = c_variant_new_boolean (true);
    CVariant*      doubleValue = c_variant_new_double (3.5);
    CVariant*      integerValue = c_variant_new_int64 (-7);
    CVariant*      stringValue = c_variant_new_string (c_string_view_from_cstr ("hello"));
    CVariant*      byteValue = c_variant_new_byte (255);
    CVariant*      int16Value = c_variant_new_int16 (-16);
    CVariant*      uint32Value = c_variant_new_uint32 (32);
    CVariant*      pathValue = c_variant_new_object_path (c_string_view_from_cstr ("/org/example/Test"));
    CVariant*      signatureValue = c_variant_new_signature (c_string_view_from_cstr ("a{sv}"));
    CVariant*      maybeValue = c_variant_new_maybe (integerValue);
    CVariant*      emptyMaybe = c_variant_new_maybe_empty (C_VARIANT_TYPE_STRING);
    CVariant*      variantValue = c_variant_new_variant (stringValue);
    CVariant*      entryValue = c_variant_new_dict_entry (stringValue, integerValue);
    CVariant*      dictionary;
    CVariant*      emptyDictionary = c_variant_new_empty_dictionary (C_VARIANT_TYPE_STRING, C_VARIANT_TYPE_INT64);
    CVariant*      fixedArray;
    CVariant*      byteString;
    CVariant*      stringArray;
    CVariant*      objectPathArray;
    CVariant*      children[] = {booleanValue, integerValue};
    CVariant*      tuple = c_variant_new_tuple (children, 2);
    CVariant*      array = c_variant_new_array (children, 2);
    CVariant*      child;
    CVariant*      nested;
    CVariant*      key;
    CVariant*      value;
    size_t         childCount;
    bool           booleanResult;
    double         doubleResult;
    int64_t        integerResult;
    CStringView    stringResult;
    CStringView    pathResult;
    CStringView    signatureResult;
    uint8_t        byteResult;
    int16_t        int16Result;
    uint32_t       uint32Result;
    CVariantType   childType;
    CVariantType   elementType;
    unsigned char* bytesResult;
    size_t         bytesSize;
    char*          duplicatedString;
    size_t         duplicatedStringSize;
    char**         stringArrayResult;
    size_t         stringArrayCount;
    char**         objectPathArrayResult;
    size_t         objectPathArrayCount;
    int            compareResult;
    char*          printed;
    size_t         printedSize;
    size_t         index;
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
    byteString = c_variant_new_bytestring (c_string_view_from_cstr ("bytes"));
    {
        const char* strings[] = {"one", "two"};
        const char* paths[] = {"/one", "/two"};
        stringArray = c_variant_new_string_array (strings, 2);
        objectPathArray = c_variant_new_object_path_array (paths, 2);
    }
    assert (tuple != NULL && array != NULL && dictionary != NULL && fixedArray != NULL);
    assert (byteString != NULL && stringArray != NULL && objectPathArray != NULL);
    assert (c_variant_get_boolean (booleanValue, &booleanResult) == 0 && booleanResult);
    assert (c_variant_get_double (doubleValue, &doubleResult) == 0 && doubleResult == 3.5);
    assert (c_variant_get_int64 (integerValue, &integerResult) == 0 && integerResult == -7);
    assert (c_variant_get_byte (byteValue, &byteResult) == 0 && byteResult == 255);
    assert (c_variant_get_int16 (int16Value, &int16Result) == 0 && int16Result == -16);
    assert (c_variant_get_uint32 (uint32Value, &uint32Result) == 0 && uint32Result == 32);
    assert (c_variant_get_object_path (pathValue, &pathResult) == 0 && pathResult.size == 17);
    assert (c_variant_get_signature (signatureValue, &signatureResult) == 0 && signatureResult.size == 5);
    assert (c_variant_classify (stringValue) == C_VARIANT_CLASS_STRING);
    assert (c_variant_classify (dictionary) == C_VARIANT_CLASS_ARRAY);
    assert (c_variant_check_format_string (stringValue, "s", false));
    assert (c_variant_check_format_string (stringValue, "&s", false));
    assert (!c_variant_check_format_string (stringValue, "&s", true));
    assert (!c_variant_check_format_string (stringValue, "x", false));
    assert (c_variant_dup_string (stringValue, &duplicatedString, &duplicatedStringSize) == 0 &&
            duplicatedStringSize == 5 && strcmp (duplicatedString, "hello") == 0);
    c_free (duplicatedString);
    assert (c_variant_dup_object_path (pathValue, &duplicatedString, &duplicatedStringSize) == 0 &&
            duplicatedStringSize == 17 && strcmp (duplicatedString, "/org/example/Test") == 0);
    c_free (duplicatedString);
    assert (c_variant_dup_signature (signatureValue, &duplicatedString, &duplicatedStringSize) == 0 &&
            duplicatedStringSize == 5 && strcmp (duplicatedString, "a{sv}") == 0);
    c_free (duplicatedString);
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
    assert (c_variant_dup_bytestring (byteString, &bytesResult, &bytesSize) == 0 && bytesSize == 5 &&
            memcmp (bytesResult, "bytes", 5) == 0);
    c_free (bytesResult);
    assert (c_variant_dup_string_array (stringArray, &stringArrayResult, &stringArrayCount) == 0 &&
            stringArrayCount == 2 && strcmp (stringArrayResult[0], "one") == 0 &&
            strcmp (stringArrayResult[1], "two") == 0);
    c_strv_free (stringArrayResult, stringArrayCount);
    assert (c_variant_dup_object_path_array (objectPathArray, &objectPathArrayResult, &objectPathArrayCount) == 0 &&
            objectPathArrayCount == 2 && strcmp (objectPathArrayResult[0], "/one") == 0 &&
            strcmp (objectPathArrayResult[1], "/two") == 0);
    c_strv_free (objectPathArrayResult, objectPathArrayCount);
    {
        CVariant*     emptyBytes = c_variant_new_bytestring ((CStringView){NULL, 0});
        CVariant*     emptyStrings = c_variant_new_string_array (NULL, 0);
        unsigned char byteSentinel = 0x7f;
        char*         stringSentinel = (char*)&byteSentinel;
        size_t        outputCount = 23;
        assert (emptyBytes != NULL && emptyStrings != NULL);
        assert (c_variant_dup_bytestring (emptyBytes, &bytesResult, &bytesSize) == 0 && bytesSize == 0 &&
                bytesResult != NULL);
        c_free (bytesResult);
        assert (c_variant_dup_string_array (emptyStrings, &stringArrayResult, &stringArrayCount) == 0 &&
                stringArrayCount == 0 && stringArrayResult != NULL && stringArrayResult[0] == NULL);
        c_strv_free (stringArrayResult, stringArrayCount);
        bytesResult = NULL;
        bytesSize = 0;
        errno = 0;
        assert (c_variant_dup_bytestring (stringValue, &bytesResult, &bytesSize) == -1 && errno == EINVAL &&
                bytesResult == NULL && bytesSize == 0);
        stringArrayResult = &stringSentinel;
        assert (c_variant_dup_string_array (stringValue, &stringArrayResult, &outputCount) == -1 && errno == EINVAL &&
                stringArrayResult == &stringSentinel && outputCount == 23);
        c_variant_unref (emptyBytes);
        c_variant_unref (emptyStrings);
    }
    assert (c_variant_dictionary_lookup (dictionary, stringValue, &value) == 0 && value == integerValue);
    c_variant_unref (value);
    assert (c_variant_dictionary_lookup (dictionary, pathValue, &value) == -1 && value == NULL);
    assert (c_variant_is_normal_form (dictionary));
    {
        CVariant* duplicateEntry = c_variant_new_dict_entry (stringValue, integerValue);
        CVariant* duplicateEntries[] = {entryValue, duplicateEntry};
        CVariant* duplicateDictionary = c_variant_new_dictionary (duplicateEntries, 2);
        CVariant* normalDictionary;
        size_t    normalCount;

        assert (duplicateEntry != NULL && duplicateDictionary != NULL);
        assert (!c_variant_is_normal_form (duplicateDictionary));
        normalDictionary = c_variant_get_normal_form (duplicateDictionary);
        assert (normalDictionary != NULL);
        assert (c_variant_is_normal_form (normalDictionary));
        assert (c_variant_n_children (normalDictionary, &normalCount) == 0);
        assert (normalCount == 1);
        c_variant_unref (normalDictionary);
        c_variant_unref (duplicateDictionary);
        c_variant_unref (duplicateEntry);
    }
    {
        CVariant* normalDictionary = c_variant_get_normal_form (dictionary);
        assert (normalDictionary == dictionary);
        c_variant_unref (normalDictionary);
    }
    assert (c_variant_ref_sink (dictionary) == dictionary && c_variant_take_ref (dictionary) == dictionary);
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
    {
        CVariant*   formatted = c_variant_new_format ("(is)", 42, "format");
        CVariant*   formattedVa = variant_new_va_helper ("(is)", 77, "va");
        CVariant*   formattedChildren[] = {integerValue, integerValue};
        CVariant*   formattedArray = c_variant_new_format ("ax", (size_t)2, formattedChildren);
        CVariant*   emptyFormattedArray = c_variant_new_format ("a(is)", (size_t)0, NULL);
        CVariant*   wrongFormattedArray;
        CVariant**  extracted = NULL;
        CVariant**  extractedArray = NULL;
        CStringView formattedText = {NULL, 0};
        int32_t     formattedInteger = 0;
        size_t      formattedCount = 0;
        size_t      extractedCount = 0;
        char*       emptyArraySignature;

        assert (formatted != NULL);
        assert (formattedVa != NULL);
        assert (formattedArray != NULL);
        assert (emptyFormattedArray != NULL);
        emptyArraySignature = c_variant_dup_type_signature (emptyFormattedArray);
        assert (emptyArraySignature != NULL && strcmp (emptyArraySignature, "a(is)") == 0);
        c_free (emptyArraySignature);
        wrongFormattedArray = c_variant_new_format ("ax", (size_t)1, &formatted);
        assert (wrongFormattedArray == NULL && errno == EINVAL);
        assert (c_variant_get_format (formatted, "(is)", &formattedInteger, &formattedText) == 0 &&
                formattedInteger == 42 && formattedText.size == 6 && strcmp (formattedText.data, "format") == 0);
        assert (variant_get_va_helper (formattedVa, "(is)", &formattedInteger, &formattedText) == 0 &&
                formattedInteger == 77 && formattedText.size == 2 && strcmp (formattedText.data, "va") == 0);
        assert (c_variant_get_format (formattedArray, "ax", &formattedCount, &extractedArray) == 0 &&
                formattedCount == 2 && extractedArray[0] != NULL && extractedArray[1] != NULL);
        c_variant_unref (extractedArray[0]);
        c_variant_unref (extractedArray[1]);
        c_free (extractedArray);
        extractedArray = NULL;
        assert (c_variant_get_format (emptyFormattedArray, "a(is)", &formattedCount, &extractedArray) == 0 &&
                formattedCount == 0 && extractedArray[0] == NULL);
        {
            const char*          strv[] = {"alpha", "beta", NULL};
            const char*          sigv[] = {"s", "a{sv}", NULL};
            const unsigned char  bytes[] = {'b', 'y', 't', 'e'};
            char**               extractedStrv = NULL;
            char**               extractedSigv = NULL;
            unsigned char*       extractedBytes = NULL;
            const unsigned char* borrowedBytes = NULL;
            const unsigned char* borrowedBytesAgain = NULL;
            size_t               extractedBytesSize = 0;
            size_t               borrowedBytesSize = 0;
            size_t               borrowedBytesSizeAgain = 0;
            const char*          borrowedText = NULL;
            CVariant*            embedded = c_variant_new_format ("@s", stringValue);
            CVariant*            wildcard = c_variant_new_format ("?", integerValue);
            CVariant*            caretArray = c_variant_new_format ("^as", strv);
            CVariant*            signatureArray = c_variant_new_format ("^ag", sigv);
            CVariant*            byteStringArray = c_variant_new_format ("^ay", bytes, sizeof (bytes));
            CVariant*            borrowedByteStringArray = c_variant_new_format ("^&ay", bytes, sizeof (bytes));
            CVariant*            formattedMaybe = c_variant_new_format ("ms", NULL);
            CVariant*            wrongMaybe = c_variant_new_format ("mx", stringValue);
            CVariant*            embeddedOut = NULL;
            CVariant*            wildcardOut = NULL;
            CVariant*            maybeOut = stringValue;

            assert (embedded != NULL && c_variant_get_format (embedded, "@s", &embeddedOut) == 0 &&
                    embeddedOut == stringValue);
            assert (wildcard != NULL && c_variant_get_format (wildcard, "?", &wildcardOut) == 0 &&
                    wildcardOut == integerValue);
            assert (c_variant_get_format (stringValue, "&s", &borrowedText) == 0 &&
                    strcmp (borrowedText, "hello") == 0);
            assert (caretArray != NULL && c_variant_get_format (caretArray, "^as", &extractedStrv) == 0 &&
                    strcmp (extractedStrv[0], "alpha") == 0 && strcmp (extractedStrv[1], "beta") == 0 &&
                    extractedStrv[2] == NULL);
            assert (signatureArray != NULL && c_variant_get_format (signatureArray, "^ag", &extractedSigv) == 0 &&
                    strcmp (extractedSigv[0], "s") == 0 && strcmp (extractedSigv[1], "a{sv}") == 0 &&
                    extractedSigv[2] == NULL);
            assert (byteStringArray != NULL &&
                    c_variant_get_format (byteStringArray, "^ay", &extractedBytes, &extractedBytesSize) == 0 &&
                    extractedBytesSize == sizeof (bytes) && memcmp (extractedBytes, bytes, sizeof (bytes)) == 0);
            assert (borrowedByteStringArray != NULL &&
                    c_variant_check_format_string (borrowedByteStringArray, "^&ay", false));
            assert (c_variant_check_format_string (byteStringArray, "^&ay", false));
            assert (c_variant_get_format (byteStringArray, "^&ay", &borrowedBytes, &borrowedBytesSize) == 0 &&
                    borrowedBytesSize == sizeof (bytes) && memcmp (borrowedBytes, bytes, sizeof (bytes)) == 0);
            assert (c_variant_get_format (byteStringArray, "^&ay", &borrowedBytesAgain, &borrowedBytesSizeAgain) == 0 &&
                    borrowedBytesAgain == borrowedBytes && borrowedBytesSizeAgain == borrowedBytesSize);
            assert (formattedMaybe != NULL && c_variant_get_format (formattedMaybe, "ms", &maybeOut) == 0 &&
                    maybeOut == NULL);
            assert (wrongMaybe == NULL && errno == EINVAL);
            c_strfreev (extractedSigv);
            c_strfreev (extractedStrv);
            c_free (extractedBytes);
            c_variant_unref (embeddedOut);
            c_variant_unref (wildcardOut);
            c_variant_unref (embedded);
            c_variant_unref (wildcard);
            c_variant_unref (caretArray);
            c_variant_unref (signatureArray);
            c_variant_unref (byteStringArray);
            c_variant_unref (borrowedByteStringArray);
            c_variant_unref (formattedMaybe);
        }
        assert (c_variant_dup_children (formatted, &extracted, &extractedCount) == 0 && extractedCount == 2);
        c_variant_unref (extracted[0]);
        c_variant_unref (extracted[1]);
        c_free (extractedArray);
        c_free (extracted);
        c_variant_unref (formatted);
        c_variant_unref (formattedVa);
        c_variant_unref (formattedArray);
        c_variant_unref (emptyFormattedArray);
    }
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
    c_variant_unref (byteString);
    c_variant_unref (stringArray);
    c_variant_unref (objectPathArray);
    c_variant_unref (tuple);
    c_variant_unref (array);
    c_variant_unref (stringValue);
    return 0;
}
