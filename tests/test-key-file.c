#include <clib/key-file.h>
#include <clib/memory.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

static void test_key_file_round_trip (void)
{
    CKeyFile* keyFile = c_key_file_new ();
    char*     value;
    char*     data;
    size_t    size;
    assert (keyFile != NULL);
    assert (c_key_file_load (keyFile,
                             c_string_view_from_cstr ("# comment\n[group]\nkey=value\nkey=updated\nother=two\n"),
                             NULL) == 0);
    assert (c_key_file_has_group (keyFile, c_string_view_from_cstr ("group")));
    assert (c_key_file_has_key (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key")));
    assert (c_key_file_get_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                   &value) == 0);
    assert (strcmp (value, "updated") == 0);
    c_free (value);
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("answer"),
                                   c_string_view_from_cstr ("42")) == 0);
    {
        bool    enabled;
        int64_t count;

        assert (c_key_file_set_boolean (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("enabled"),
                                        true) == 0);
        assert (c_key_file_set_int64 (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("count"),
                                      INT64_C (42)) == 0);
        assert (c_key_file_get_boolean (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("enabled"),
                                        &enabled) == 0 &&
                enabled);
        assert (c_key_file_get_int64 (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("count"),
                                      &count) == 0 &&
                count == 42);
    }
    assert (c_key_file_to_data (keyFile, &data, &size) == 0);
    assert (size == strlen ("[group]\nkey=updated\nother=two\n[new]\nanswer=42\nenabled=true\ncount=42\n"));
    assert (strcmp (data, "[group]\nkey=updated\nother=two\n[new]\nanswer=42\nenabled=true\ncount=42\n") == 0);
    c_free (data);
    c_key_file_free (keyFile);
}

static void test_key_file_errors (void)
{
    CKeyFile* keyFile = c_key_file_new ();
    size_t    offset = 0;
    char*     value = NULL;
    assert (keyFile != NULL);
    assert (c_key_file_load (keyFile, c_string_view_from_cstr ("[group]\nkey=value\n"), NULL) == 0);
    assert (c_key_file_load (keyFile, c_string_view_from_cstr ("key=value\n"), &offset) == -1 && errno == EINVAL &&
            offset == 0);
    assert (c_key_file_get_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                   &value) == 0);
    c_free (value);
    assert (c_key_file_load (keyFile, c_string_view_from_data ("\xFF", 1), &offset) == -1 && errno == EILSEQ &&
            offset == 0);
    assert (c_key_file_load (keyFile, c_string_view_from_cstr ("[broken\n"), &offset) == -1 && errno == EINVAL &&
            offset == 0);
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("bad"),
                                   c_string_view_from_cstr ("not-an-int")) == 0);
    {
        int64_t typedValue = 99;

        errno = 0;
        assert (c_key_file_get_int64 (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("bad"),
                                      &typedValue) == -1 &&
                errno == EINVAL && typedValue == 99);
    }
    c_key_file_free (keyFile);
}

int main (void)
{
    test_key_file_round_trip ();
    test_key_file_errors ();
    return 0;
}
