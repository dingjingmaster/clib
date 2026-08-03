#include "variant-type.h"

#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>

struct _CVariantTypeSpec
{
    char* signature;
};

static int c_variant_type_parse (const char* signature, size_t* offset, size_t depth)
{
    char value;

    if (depth > 64 || signature[*offset] == '\0') {
        return -1;
    }
    value = signature[(*offset)++];
    if (value == 'b' || value == 'y' || value == 'n' || value == 'q' || value == 'i' || value == 'u' || value == 'x' ||
        value == 't' || value == 'h' || value == 'd' || value == 's' || value == 'o' || value == 'g') {
        return 0;
    }
    if (value == 'a') {
        return c_variant_type_parse (signature, offset, depth + 1);
    }
    if (value == '(') {
        while (signature[*offset] != '\0' && signature[*offset] != ')') {
            if (c_variant_type_parse (signature, offset, depth + 1) != 0) {
                return -1;
            }
        }
        if (signature[*offset] != ')') {
            return -1;
        }
        ++*offset;
        return 0;
    }
    return -1;
}

CVariantTypeSpec* c_variant_type_spec_new (const char* signature)
{
    CVariantTypeSpec* type;
    size_t            offset = 0;

    if (signature == NULL || signature[0] == '\0' || c_variant_type_parse (signature, &offset, 0) != 0 ||
        signature[offset] != '\0') {
        errno = EINVAL;
        return NULL;
    }
    type = (CVariantTypeSpec*)c_malloc (sizeof (*type));
    if (type == NULL) {
        return NULL;
    }
    type->signature = c_strdup (signature);
    if (type->signature == NULL) {
        c_free (type);
        return NULL;
    }
    return type;
}

void c_variant_type_spec_free (CVariantTypeSpec* type)
{
    if (type != NULL) {
        c_free (type->signature);
        c_free (type);
    }
}

const char* c_variant_type_spec_get_string (const CVariantTypeSpec* type)
{
    return type == NULL ? NULL : type->signature;
}

bool c_variant_type_spec_is_container (const CVariantTypeSpec* type)
{
    return type != NULL && (type->signature[0] == 'a' || type->signature[0] == '(');
}

bool c_variant_type_spec_equal (const CVariantTypeSpec* left, const CVariantTypeSpec* right)
{
    return left != NULL && right != NULL && c_str_equal (left->signature, right->signature);
}
