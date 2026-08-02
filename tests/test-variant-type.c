#include <clib/variant-type.h>

#include <errno.h>
#include <string.h>

int main (void)
{
    CVariantTypeSpec* tuple = c_variant_type_spec_new ("(bxs)");
    CVariantTypeSpec* array = c_variant_type_spec_new ("a(bxs)");

    if (tuple == NULL || array == NULL || strcmp (c_variant_type_spec_get_string (tuple), "(bxs)") != 0 ||
        !c_variant_type_spec_is_container (tuple) || !c_variant_type_spec_is_container (array) ||
        !c_variant_type_spec_equal (tuple, tuple)) {
        c_variant_type_spec_free (tuple);
        c_variant_type_spec_free (array);
        return 1;
    }
    c_variant_type_spec_free (tuple);
    c_variant_type_spec_free (array);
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
