#include <clib/variant-dict.h>

int main (void)
{
    CVariantDict* dict = c_variant_dict_new (0);
    c_variant_dict_free (dict);
    return 0;
}
