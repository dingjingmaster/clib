#include <clib/variant-iterator.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    CVariant*         first = c_variant_new_boolean (true);
    CVariant*         second = c_variant_new_boolean (false);
    CVariant*         children[] = {first, second};
    CVariant*         tuple = c_variant_new_tuple (children, 2);
    CVariant*         array = c_variant_new_array (children, 2);
    CVariant*         scalar = c_variant_new_int64 (1);
    CVariant*         child = NULL;
    CVariantIterator* iterator;
    bool              hasChild;
    bool              boolValue = false;

    assert (first != NULL && second != NULL && tuple != NULL && array != NULL && scalar != NULL);
    errno = 0;
    assert (c_variant_iterator_new (scalar) == NULL && errno == EINVAL);
    iterator = c_variant_iterator_new (tuple);
    assert (iterator != NULL);
    assert (c_variant_iterator_n_children (iterator) == 2);
    {
        CVariantIterator* copy = c_variant_iterator_copy (iterator);
        assert (copy != NULL && c_variant_iterator_n_children (copy) == 2);
        c_variant_iterator_free (copy);
    }
    c_variant_unref (tuple);
    assert (c_variant_iterator_next (iterator, &child, &hasChild) == 0 && hasChild && child == first);
    c_variant_unref (child);
    assert (c_variant_iterator_next (iterator, &child, &hasChild) == 0 && hasChild && child == second);
    c_variant_unref (child);
    child = first;
    assert (c_variant_iterator_next (iterator, &child, &hasChild) == 0 && !hasChild && child == first);
    c_variant_iterator_free (iterator);
    iterator = c_variant_iterator_new (array);
    assert (iterator != NULL);
    assert (c_variant_iterator_next (iterator, NULL, &hasChild) == 0 && hasChild);
    c_variant_iterator_free (iterator);
    iterator = c_variant_iterator_new (array);
    assert (iterator != NULL);
    assert (c_variant_iterator_next_format (iterator, "b", &hasChild, &boolValue) == 0 && hasChild && boolValue);
    assert (c_variant_iterator_loop (iterator, "b", &hasChild, &boolValue) == 0 && hasChild && !boolValue);
    boolValue = true;
    assert (c_variant_iterator_next_format (iterator, "b", &hasChild, &boolValue) == 0 && !hasChild && boolValue);
    errno = 0;
    assert (c_variant_iterator_next_format (iterator, "x", &hasChild, &boolValue) == 0 && !hasChild && boolValue);
    c_variant_iterator_free (iterator);
    iterator = NULL;
    assert (c_variant_iterator_init (&iterator, array) == 0 && iterator != NULL);
    child = c_variant_iterator_next_value (iterator);
    assert (child == first);
    c_variant_unref (child);
    child = c_variant_iterator_next_value (iterator);
    assert (child == second);
    c_variant_unref (child);
    assert (c_variant_iterator_next_value (iterator) == NULL);
    c_variant_iterator_free (iterator);
    c_variant_unref (array);
    c_variant_unref (scalar);
    c_variant_unref (first);
    c_variant_unref (second);
    return 0;
}
