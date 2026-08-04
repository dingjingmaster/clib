#include "mo.h"

#include "file.h"
#include "memory.h"

#include <errno.h>
#include <stdbool.h>
#include <string.h>

struct _CMoCatalog
{
    unsigned char* data;
    size_t         size;
    uint32_t       count;
    uint32_t       originalOffset;
    uint32_t       translationOffset;
    bool           littleEndian;
};

static uint32_t c_mo_u32 (const unsigned char* data, bool littleEndian)
{
    if (littleEndian)
        return (uint32_t)data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
    return ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) | ((uint32_t)data[2] << 8) | (uint32_t)data[3];
}

static const unsigned char* c_mo_string (const CMoCatalog* catalog, uint32_t offset, uint32_t length)
{
    if ((uint64_t)offset + length >= catalog->size)
        return NULL;
    return catalog->data[offset + length] == 0 ? catalog->data + offset : NULL;
}

static int c_mo_copy (const unsigned char* data, size_t size, char** output)
{
    char* result;
    if (output == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_malloc (size + 1);
    if (result == NULL)
        return -1;
    if (size != 0)
        memcpy (result, data, size);
    result[size] = '\0';
    *output = result;
    return 0;
}

CMoCatalog* c_mo_catalog_new (void)
{
    return c_calloc (1, sizeof (CMoCatalog));
}

void c_mo_catalog_free (CMoCatalog* catalog)
{
    if (catalog == NULL)
        return;
    c_free (catalog->data);
    c_free (catalog);
}

int c_mo_catalog_load (CMoCatalog* catalog, CStringView data, size_t* errorOffset)
{
    CMoCatalog parsed = {0};
    uint32_t   magic;
    uint32_t   revision;
    uint64_t   tablesSize;
    size_t     index;
    if (catalog == NULL || (data.size != 0 && data.data == NULL)) {
        errno = EINVAL;
        return -1;
    }
    if (data.size < 28)
        goto parse_error;
    parsed.data = c_memdup (data.data, data.size);
    if (parsed.data == NULL)
        return -1;
    parsed.size = data.size;
    magic = c_mo_u32 (parsed.data, true);
    if (magic == 0x950412deu)
        parsed.littleEndian = true;
    else if (magic == 0xde120495u)
        parsed.littleEndian = false;
    else
        goto parse_error_owned;
    revision = c_mo_u32 (parsed.data + 4, parsed.littleEndian);
    parsed.count = c_mo_u32 (parsed.data + 8, parsed.littleEndian);
    parsed.originalOffset = c_mo_u32 (parsed.data + 12, parsed.littleEndian);
    parsed.translationOffset = c_mo_u32 (parsed.data + 16, parsed.littleEndian);
    if (revision != 0 || parsed.count > (uint32_t)(SIZE_MAX / 8))
        goto parse_error_owned;
    tablesSize = (uint64_t)parsed.count * 8;
    if ((uint64_t)parsed.originalOffset + tablesSize > parsed.size ||
        (uint64_t)parsed.translationOffset + tablesSize > parsed.size)
        goto parse_error_owned;
    for (index = 0; index < parsed.count; ++index) {
        const unsigned char* original = parsed.data + parsed.originalOffset + index * 8;
        const unsigned char* translation = parsed.data + parsed.translationOffset + index * 8;
        if (c_mo_string (&parsed, c_mo_u32 (original, parsed.littleEndian),
                         c_mo_u32 (original + 4, parsed.littleEndian)) == NULL ||
            c_mo_string (&parsed, c_mo_u32 (translation, parsed.littleEndian),
                         c_mo_u32 (translation + 4, parsed.littleEndian)) == NULL)
            goto parse_error_owned;
    }
    c_free (catalog->data);
    *catalog = parsed;
    if (errorOffset != NULL)
        *errorOffset = data.size;
    return 0;
parse_error_owned:
    c_free (parsed.data);
parse_error:
    if (errorOffset != NULL)
        *errorOffset = 0;
    errno = EINVAL;
    return -1;
}

int c_mo_catalog_load_from_file (CMoCatalog* catalog, const char* path, size_t* errorOffset)
{
    void*  data;
    size_t size;
    int    result;

    if (catalog == NULL || path == NULL || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_file_read_all (path, &data, &size) != 0)
        return -1;
    result = c_mo_catalog_load (catalog, c_string_view_from_data (data, size), errorOffset);
    c_free (data);
    return result;
}

static int c_mo_find (const CMoCatalog* catalog, CStringView msgid, const unsigned char** translation, uint32_t* length)
{
    uint32_t index;
    for (index = 0; index < catalog->count; ++index) {
        const unsigned char* original = catalog->data + catalog->originalOffset + index * 8;
        uint32_t             originalLength = c_mo_u32 (original, catalog->littleEndian);
        const unsigned char* originalData =
            c_mo_string (catalog, c_mo_u32 (original + 4, catalog->littleEndian), originalLength);
        if (originalData != NULL && originalLength == msgid.size &&
            memcmp (originalData, msgid.data, msgid.size) == 0) {
            const unsigned char* item = catalog->data + catalog->translationOffset + index * 8;
            *translation = c_mo_string (catalog, c_mo_u32 (item + 4, catalog->littleEndian),
                                        c_mo_u32 (item, catalog->littleEndian));
            *length = c_mo_u32 (item, catalog->littleEndian);
            return *translation == NULL ? -1 : 0;
        }
    }
    return 1;
}

int c_mo_catalog_translate (const CMoCatalog* catalog, CStringView msgid, char** translation)
{
    const unsigned char* result;
    uint32_t             length;
    int                  found;
    if (catalog == NULL || (msgid.size != 0 && msgid.data == NULL) || translation == NULL) {
        errno = EINVAL;
        return -1;
    }
    found = c_mo_find (catalog, msgid, &result, &length);
    if (found < 0) {
        errno = EINVAL;
        return -1;
    }
    if (found == 0)
        return c_mo_copy (result, length, translation);
    return c_mo_copy ((const unsigned char*)msgid.data, msgid.size, translation);
}

int c_mo_catalog_translate_plural (const CMoCatalog* catalog, CStringView msgid, CStringView msgidPlural, uint64_t n,
                                   char** translation)
{
    const unsigned char* result;
    uint32_t             length;
    uint32_t             form = n == 1 ? 0 : 1;
    const unsigned char* selected;
    uint32_t             selectedLength;
    int                  found;
    if (catalog == NULL || translation == NULL) {
        errno = EINVAL;
        return -1;
    }
    found = c_mo_find (catalog, msgid, &result, &length);
    if (found == 0) {
        selected = result;
        selectedLength = length;
        while (form != 0 && selectedLength != 0) {
            if (*selected++ == 0)
                --form;
            --selectedLength;
        }
        return c_mo_copy (selected, selectedLength, translation);
    }
    return c_mo_copy (n == 1 ? (const unsigned char*)msgid.data : (const unsigned char*)msgidPlural.data,
                      n == 1 ? msgid.size : msgidPlural.size, translation);
}
