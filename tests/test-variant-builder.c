#include <clib/variant-builder.h>

#include <assert.h>

int main (void)
{
    CVariantBuilder* tupleBuilder = c_variant_builder_new (C_VARIANT_BUILDER_TUPLE);
    CVariantBuilder* arrayBuilder = c_variant_builder_new (C_VARIANT_BUILDER_ARRAY);
    CVariant*        first = c_variant_new_int64 (1);
    CVariant*        second = c_variant_new_int64 (2);
    CVariant*        tuple;
    CVariant*        array;
    assert (tupleBuilder != NULL && arrayBuilder != NULL && first != NULL && second != NULL);
    assert (c_variant_builder_add (tupleBuilder, first) == 0 && c_variant_builder_add (tupleBuilder, second) == 0);
    assert (c_variant_builder_add (arrayBuilder, first) == 0 && c_variant_builder_add (arrayBuilder, second) == 0);
    tuple = c_variant_builder_end (tupleBuilder);
    array = c_variant_builder_end (arrayBuilder);
    assert (tuple != NULL && array != NULL);
    c_variant_unref (tuple);
    c_variant_unref (array);
    c_variant_unref (first);
    c_variant_unref (second);
    c_variant_builder_free (tupleBuilder);
    c_variant_builder_free (arrayBuilder);
    return 0;
}
