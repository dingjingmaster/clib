#include <clib/variant-builder.h>

#include <assert.h>

int main (void)
{
    CVariantBuilder* tupleBuilder = c_variant_builder_new (C_VARIANT_BUILDER_TUPLE);
    CVariantBuilder* arrayBuilder = c_variant_builder_new (C_VARIANT_BUILDER_ARRAY);
    CVariantBuilder* entryBuilder = c_variant_builder_new_typed (C_VARIANT_BUILDER_DICT_ENTRY, C_VARIANT_TYPE_STRING);
    CVariantBuilder* dictionaryBuilder = c_variant_builder_new_dictionary (C_VARIANT_TYPE_STRING, C_VARIANT_TYPE_INT64);
    CVariantBuilder* fixedBuilder = c_variant_builder_new_typed (C_VARIANT_BUILDER_FIXED_ARRAY, C_VARIANT_TYPE_INT64);
    CVariant*        first = c_variant_new_int64 (1);
    CVariant*        second = c_variant_new_int64 (2);
    CVariant*        tuple;
    CVariant*        array;
    CVariant*        entryKey = c_variant_new_string (c_string_view_from_cstr ("key"));
    CVariant*        entry;
    CVariant*        dictionary;
    CVariant*        fixed;
    assert (tupleBuilder != NULL && arrayBuilder != NULL && entryBuilder != NULL && dictionaryBuilder != NULL &&
            fixedBuilder != NULL && first != NULL && second != NULL && entryKey != NULL);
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
    c_variant_unref (tuple);
    c_variant_unref (array);
    c_variant_unref (entry);
    c_variant_unref (dictionary);
    c_variant_unref (fixed);
    c_variant_unref (entryKey);
    c_variant_unref (first);
    c_variant_unref (second);
    c_variant_builder_free (tupleBuilder);
    c_variant_builder_free (arrayBuilder);
    c_variant_builder_free (entryBuilder);
    c_variant_builder_free (dictionaryBuilder);
    c_variant_builder_free (fixedBuilder);
    return 0;
}
