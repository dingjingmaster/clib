#include <clib/file.h>
#include <clib/memory.h>
#include <clib/mo.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void put32 (unsigned char* data, uint32_t value)
{
    data[0] = (unsigned char)value;
    data[1] = (unsigned char)(value >> 8);
    data[2] = (unsigned char)(value >> 16);
    data[3] = (unsigned char)(value >> 24);
}

int main (void)
{
    unsigned char mo[110] = {0};
    CMoCatalog*   catalog = c_mo_catalog_new ();
    char*         translation;
    size_t        errorOffset;
    put32 (mo, 0x950412deu);
    put32 (mo + 8, 2);
    put32 (mo + 12, 28);
    put32 (mo + 16, 44);
    put32 (mo + 28, 0);
    put32 (mo + 32, 76);
    put32 (mo + 36, 5);
    put32 (mo + 40, 77);
    put32 (mo + 44, 0);
    put32 (mo + 48, 83);
    put32 (mo + 52, 9);
    put32 (mo + 56, 84);
    memcpy (mo + 76, "\0hello\0", 7);
    memcpy (mo + 83, "\0one\0many\0", 11);
    assert (catalog != NULL);
    errno = 0;
    assert (c_mo_catalog_load_domain (catalog, "/tmp", "C", "clib-no-such-domain", &errorOffset) == -1 &&
            errno == ENOENT);
    assert (c_mo_catalog_load (catalog, c_string_view_from_data ((const char*)mo, sizeof (mo)), &errorOffset) == 0);
    assert (c_mo_catalog_translate (catalog, c_string_view_from_cstr ("hello"), &translation) == 0 &&
            strcmp (translation, "one\0many") == 0);
    c_free (translation);
    {
        unsigned char invalid[28] = {0};

        errorOffset = 99;
        errno = 0;
        assert (c_mo_catalog_load (catalog, c_string_view_from_data ((const char*)invalid, sizeof (invalid)),
                                   &errorOffset) == -1 &&
                errno == EINVAL && errorOffset == 0);
        assert (c_mo_catalog_translate (catalog, c_string_view_from_cstr ("hello"), &translation) == 0 &&
                strcmp (translation, "one\0many") == 0);
        c_free (translation);
    }
    assert (c_mo_catalog_translate_context (catalog, c_string_view_from_cstr ("menu"),
                                            c_string_view_from_cstr ("hello"), &translation) == 0 &&
            strcmp (translation, "hello") == 0);
    c_free (translation);
    assert (c_mo_catalog_translate_plural (catalog, c_string_view_from_cstr ("missing"),
                                           c_string_view_from_cstr ("missings"), 2, &translation) == 0 &&
            strcmp (translation, "missings") == 0);
    c_free (translation);
    assert (c_mo_catalog_translate_context_plural (catalog, c_string_view_from_cstr ("menu"),
                                                   c_string_view_from_cstr ("one"), c_string_view_from_cstr ("many"), 2,
                                                   &translation) == 0 &&
            strcmp (translation, "many") == 0);
    c_free (translation);
    {
        CStringView invalid = {NULL, 1};
        char*       preserved = (char*)"preserved";

        translation = preserved;
        errno = 0;
        assert (c_mo_catalog_translate_plural (catalog, c_string_view_from_cstr ("missing"), invalid, 2,
                                               &translation) == -1 &&
                errno == EINVAL && translation == preserved);
        translation = preserved;
        errno = 0;
        assert (c_mo_catalog_translate_context_plural (catalog, c_string_view_from_cstr ("menu"),
                                                        c_string_view_from_cstr ("missing"), invalid, 2,
                                                        &translation) == -1 &&
                errno == EINVAL && translation == preserved);
    }
    {
        char*       path = NULL;
        CMoCatalog* loaded = c_mo_catalog_new ();
        assert (loaded != NULL && c_file_create_temp (&path) == 0);
        assert (c_file_write_all (path, mo, sizeof (mo)) == 0);
        assert (c_mo_catalog_load_from_file (loaded, path, &errorOffset) == 0);
        assert (c_mo_catalog_translate (loaded, c_string_view_from_cstr ("hello"), &translation) == 0 &&
                strcmp (translation, "one\0many") == 0);
        c_free (translation);
        c_mo_catalog_free (loaded);
        remove (path);
        c_free (path);
    }
    c_mo_catalog_free (catalog);
    return 0;
}
