#include <clib/variant-type.h>

int main (void)
{
    CVariantTypeSpec* type = c_variant_type_spec_new ("b");
    c_variant_type_spec_free (type);
    return 0;
}
