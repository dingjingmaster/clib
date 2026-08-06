#include <clib/variant-builder.h>

#include <assert.h>
#include <errno.h>
#include <inttypes.h>
#include <string.h>

int main (void)
{
    CVariantBuilder* tupleBuilder = c_variant_builder_new (C_VARIANT_BUILDER_TUPLE);
    CVariantBuilder* arrayBuilder = c_variant_builder_new (C_VARIANT_BUILDER_ARRAY);
    CVariantBuilder* entryBuilder = c_variant_builder_new_typed (C_VARIANT_BUILDER_DICT_ENTRY, C_VARIANT_TYPE_STRING);
    CVariantBuilder* dictionaryBuilder = c_variant_builder_new_dictionary (C_VARIANT_TYPE_STRING, C_VARIANT_TYPE_INT64);
    CVariantBuilder* fixedBuilder = c_variant_builder_new_typed (C_VARIANT_BUILDER_FIXED_ARRAY, C_VARIANT_TYPE_INT64);
    CVariantBuilder* typedTupleBuilder = c_variant_builder_new_signature ("(xs)");
    CVariantBuilder* typedArrayBuilder = c_variant_builder_new_signature ("as");
    CVariantBuilder* typedEntryBuilder = c_variant_builder_new_signature ("{sx}");
    CVariantBuilder* typedDictionaryBuilder = c_variant_builder_new_signature ("a{sx}");
    CVariantBuilder* formatBuilder = c_variant_builder_new_signature ("(sx)");
    CVariantBuilder* parsedBuilder = c_variant_builder_new (C_VARIANT_BUILDER_TUPLE);
    CVariant*        first = c_variant_new_int64 (1);
    CVariant*        second = c_variant_new_int64 (2);
    CVariant*        tuple;
    CVariant*        array;
    CVariant*        entryKey = c_variant_new_string (c_string_view_from_cstr ("key"));
    CVariant*        entry;
    CVariant*        dictionary;
    CVariant*        fixed;
    CVariant*        typedTuple;
    CVariant*        typedArray;
    CVariant*        typedEntry;
    CVariant*        typedDictionary;
    CVariant*        formatTuple;
    CVariant*        parsedTuple;
    CVariant*        stringValue = c_variant_new_string (c_string_view_from_cstr ("value"));
    CVariant*        ownedValue = c_variant_new_string (c_string_view_from_cstr ("owned"));
    CVariantBuilder* nestedBuilder = c_variant_builder_new (C_VARIANT_BUILDER_TUPLE);
    CVariant*        nested;
    CStringView      extractedText;
    int64_t          extractedInteger;
    assert (tupleBuilder != NULL && arrayBuilder != NULL && entryBuilder != NULL && dictionaryBuilder != NULL &&
            fixedBuilder != NULL && typedTupleBuilder != NULL && typedArrayBuilder != NULL &&
            typedEntryBuilder != NULL && typedDictionaryBuilder != NULL && formatBuilder != NULL &&
            parsedBuilder != NULL && first != NULL && second != NULL && entryKey != NULL && stringValue != NULL &&
            ownedValue != NULL && nestedBuilder != NULL);
    assert (c_variant_builder_add (tupleBuilder, first) == 0 && c_variant_builder_add (tupleBuilder, second) == 0);
    assert (c_variant_builder_add (arrayBuilder, first) == 0 && c_variant_builder_add (arrayBuilder, second) == 0);
    tuple = c_variant_builder_end (tupleBuilder);
    array = c_variant_builder_end (arrayBuilder);
    assert (tuple != NULL && array != NULL);
    assert (c_variant_builder_add (entryBuilder, entryKey) == 0 && c_variant_builder_add (entryBuilder, first) == 0);
    entry = c_variant_builder_end (entryBuilder);
    assert (entry != NULL);
    assert (c_variant_builder_add (dictionaryBuilder, entry) == 0);
    dictionary = c_variant_builder_end (dictionaryBuilder);
    assert (dictionary != NULL);
    assert (c_variant_builder_add (fixedBuilder, first) == 0 && c_variant_builder_add (fixedBuilder, second) == 0);
    fixed = c_variant_builder_end (fixedBuilder);
    assert (fixed != NULL);
    assert (c_variant_builder_add (typedTupleBuilder, first) == 0 &&
            c_variant_builder_add (typedTupleBuilder, stringValue) == 0);
    typedTuple = c_variant_builder_end (typedTupleBuilder);
    assert (typedTuple != NULL);
    assert (c_variant_builder_add (typedArrayBuilder, stringValue) == 0);
    typedArray = c_variant_builder_end (typedArrayBuilder);
    assert (typedArray != NULL);
    assert (c_variant_builder_add (typedEntryBuilder, entryKey) == 0 &&
            c_variant_builder_add (typedEntryBuilder, first) == 0);
    typedEntry = c_variant_builder_end (typedEntryBuilder);
    assert (typedEntry != NULL);
    assert (c_variant_builder_add (typedDictionaryBuilder, typedEntry) == 0);
    typedDictionary = c_variant_builder_end (typedDictionaryBuilder);
    assert (typedDictionary != NULL);
    assert (c_variant_builder_add_format (formatBuilder, "s", "format") == 0);
    assert (c_variant_builder_add_value (formatBuilder, first) == 0);
    formatTuple = c_variant_builder_end (formatBuilder);
    assert (formatTuple != NULL);
    assert (c_variant_get_format (formatTuple, "(sx)", &extractedText, &extractedInteger) == 0 &&
            extractedText.size == 6 && memcmp (extractedText.data, "format", 6) == 0 && extractedInteger == 1);
    assert (c_variant_builder_add_value (parsedBuilder, ownedValue) == 0);
    c_variant_unref (ownedValue);
    ownedValue = NULL;
    assert (c_variant_builder_add_parsed (parsedBuilder, "i%" PRId64, (int64_t)42) == 0);
    parsedTuple = c_variant_builder_end (parsedBuilder);
    assert (parsedTuple != NULL);
    assert (c_variant_get_format (parsedTuple, "(sx)", &extractedText, &extractedInteger) == 0 &&
            extractedText.size == 5 && memcmp (extractedText.data, "owned", 5) == 0 && extractedInteger == 42);
    assert (c_variant_builder_open (nestedBuilder, C_VARIANT_BUILDER_TUPLE) == 0);
    assert (c_variant_builder_add (nestedBuilder, first) == 0);
    assert (c_variant_builder_end (nestedBuilder) == NULL && errno == EBUSY);
    assert (c_variant_builder_open (nestedBuilder, C_VARIANT_BUILDER_TUPLE) == 0);
    assert (c_variant_builder_add (nestedBuilder, second) == 0);
    assert (c_variant_builder_close (nestedBuilder) == 0);
    assert (c_variant_builder_close (nestedBuilder) == 0);
    assert (c_variant_builder_add (nestedBuilder, stringValue) == 0);
    nested = c_variant_builder_end (nestedBuilder);
    assert (nested != NULL);
    c_variant_unref (tuple);
    c_variant_unref (array);
    c_variant_unref (entry);
    c_variant_unref (dictionary);
    c_variant_unref (fixed);
    c_variant_unref (typedTuple);
    c_variant_unref (typedArray);
    c_variant_unref (typedEntry);
    c_variant_unref (typedDictionary);
    c_variant_unref (formatTuple);
    c_variant_unref (parsedTuple);
    c_variant_unref (nested);
    c_variant_unref (entryKey);
    c_variant_unref (first);
    c_variant_unref (second);
    c_variant_unref (stringValue);
    c_variant_unref (ownedValue);
    c_variant_builder_free (tupleBuilder);
    c_variant_builder_free (arrayBuilder);
    c_variant_builder_free (entryBuilder);
    c_variant_builder_free (dictionaryBuilder);
    c_variant_builder_free (fixedBuilder);
    c_variant_builder_free (typedTupleBuilder);
    c_variant_builder_free (typedArrayBuilder);
    c_variant_builder_free (typedEntryBuilder);
    c_variant_builder_free (typedDictionaryBuilder);
    c_variant_builder_free (formatBuilder);
    c_variant_builder_free (parsedBuilder);
    c_variant_builder_free (nestedBuilder);
    return 0;
}
