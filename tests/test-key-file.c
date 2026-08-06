#include <clib/bytes.h>
#include <clib/file.h>
#include <clib/key-file.h>
#include <clib/memory.h>
#include <clib/path.h>
#include <clib/string-util.h>

#include <assert.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_key_file_file_io (void)
{
    CKeyFile* source = c_key_file_new ();
    CKeyFile* loaded = c_key_file_new ();
    char*     path = NULL;
    char*     directory = NULL;
    char*     file = NULL;
    char*     fullPath = NULL;
    char*     value = NULL;
    size_t    offset = 0;

    assert (source != NULL && loaded != NULL && c_file_create_temp (&path) == 0);
    assert (c_key_file_ref (source) == source);
    assert (c_key_file_set_string (source, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                   c_string_view_from_cstr ("value")) == 0);
    assert (c_key_file_save_to_file (source, path) == 0);
    directory = c_path_dirname (path);
    file = c_path_basename (path);
    {
        const char* directories[] = {directory};
        assert (directory != NULL && file != NULL &&
                c_key_file_load_from_dirs (loaded, file, directories, 1, &fullPath, &offset) == 0 &&
                strcmp (fullPath, path) == 0);
    }
    c_free (fullPath);
    c_free (directory);
    c_free (file);
    assert (c_key_file_load_from_file (loaded, path, &offset) == 0);
    assert (c_key_file_get_string (loaded, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                   &value) == 0 &&
            strcmp (value, "value") == 0);
    c_free (value);
    c_key_file_free (source);
    c_key_file_unref (source);
    {
        CBytes* bytes = c_bytes_new_static ("[bytes]\nkey=value\n", strlen ("[bytes]\nkey=value\n"));
        assert (bytes != NULL && c_key_file_load_from_bytes (loaded, bytes, &offset) == 0);
        c_bytes_unref (bytes);
    }
    errno = 0;
    assert (c_key_file_load_from_data_dirs (loaded, NULL, NULL, &offset) == -1 && errno == EINVAL);
    c_key_file_free (loaded);
    remove (path);
    c_free (path);
}

static void test_key_file_format_preservation (void)
{
    CKeyFile*         keyFile = c_key_file_new ();
    char*             data;
    size_t            size;
    static const char source[] = "; comment\r\n[group]\r\nkey = value\r\n\r\n";

    assert (keyFile != NULL);
    assert (c_key_file_load (keyFile, c_string_view_from_data (source, sizeof (source) - 1), NULL) == 0);
    assert (c_key_file_load_from_data (keyFile, c_string_view_from_data (source, sizeof (source) - 1), NULL) == 0);
    assert (c_key_file_to_data (keyFile, &data, &size) == 0 && size == sizeof (source) - 1 &&
            memcmp (data, source, size) == 0);
    c_free (data);
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                   c_string_view_from_cstr ("changed")) == 0);
    assert (c_key_file_to_data (keyFile, &data, &size) == 0 && strstr (data, "changed") != NULL &&
            strstr (data, "; comment") == NULL);
    c_free (data);
    c_key_file_free (keyFile);
}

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
    {
        char** names;
        size_t count;

        assert (c_key_file_get_groups (keyFile, &names, &count) == 0 && count == 1 && strcmp (names[0], "group") == 0);
        c_strv_free (names, count);
        assert (c_key_file_get_groups (keyFile, &names, NULL) == 0 && c_strv_length ((const char* const*)names) == 1 &&
                strcmp (names[0], "group") == 0);
        c_strfreev (names);
        assert (c_key_file_get_keys (keyFile, c_string_view_from_cstr ("group"), &names, &count) == 0 && count == 2 &&
                strcmp (names[0], "key") == 0 && strcmp (names[1], "other") == 0);
        c_strv_free (names, count);
        assert (c_key_file_get_keys (keyFile, c_string_view_from_cstr ("group"), &names, NULL) == 0 &&
                c_strv_length ((const char* const*)names) == 2 && strcmp (names[0], "key") == 0 &&
                strcmp (names[1], "other") == 0);
        c_strfreev (names);
    }
    assert (c_key_file_remove_key (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("other")) == 0);
    assert (!c_key_file_has_key (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("other")));
    assert (c_key_file_get_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                   &value) == 0);
    assert (strcmp (value, "updated") == 0);
    c_free (value);
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("answer"),
                                   c_string_view_from_cstr ("42")) == 0);
    {
        bool      enabled;
        int64_t   count;
        int32_t   smallCount;
        uint64_t  unsignedCount;
        double    ratio;
        int64_t   numbers[] = {INT64_C (-7), INT64_C (0), INT64_C (42)};
        int64_t*  numberValues;
        size_t    numberCount;
        int32_t   smallNumbers[] = {INT32_MIN, INT32_C (0), INT32_MAX};
        int32_t*  smallNumberValues;
        size_t    smallNumberCount;
        bool      flags[] = {true, false, true};
        bool*     flagValues;
        size_t    flagCount;
        double    ratios[] = {1.25, -0.5, 3.0};
        double*   ratioValues;
        size_t    ratioCount;
        uint64_t  unsignedNumbers[] = {UINT64_C (0), UINT64_MAX};
        uint64_t* unsignedNumberValues;
        size_t    unsignedNumberCount;
        char*     list[] = {"a;b", "c\\d", ""};
        char*     escapedList[] = {"line\nbreak", "tab\tvalue", "carriage\rreturn", "space value"};
        char**    values;
        size_t    valueCount;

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
        assert (c_key_file_set_int32 (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("small"),
                                      INT32_MIN) == 0);
        assert (c_key_file_get_int32 (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("small"),
                                      &smallCount) == 0 &&
                smallCount == INT32_MIN);
        assert (c_key_file_set_integer (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("integer"),
                                        456) == 0);
        assert (c_key_file_get_integer (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("integer"),
                                        &smallCount) == 0 &&
                smallCount == 456);
        assert (c_key_file_set_value (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("value"),
                                      c_string_view_from_cstr ("raw")) == 0);
        {
            char* valueCopy = NULL;
            assert (c_key_file_get_value (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("value"),
                                          &valueCopy) == 0 &&
                    strcmp (valueCopy, "raw") == 0);
            c_free (valueCopy);
        }
        assert (c_key_file_set_uint64 (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("unsigned"),
                                       UINT64_MAX) == 0);
        assert (c_key_file_get_uint64 (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("unsigned"),
                                       &unsignedCount) == 0 &&
                unsignedCount == UINT64_MAX);
        assert (c_key_file_set_double (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("ratio"),
                                       1.25) == 0);
        assert (c_key_file_get_double (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("ratio"),
                                       &ratio) == 0 &&
                fabs (ratio - 1.25) < 0.000001);
        assert (c_key_file_set_string_list (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("list"),
                                            (const char* const*)list, 3) == 0);
        assert (c_key_file_get_string_list (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("list"),
                                            &values, &valueCount) == 0 &&
                valueCount == 3);
        assert (strcmp (values[0], "a;b") == 0 && strcmp (values[1], "c\\d") == 0 && strcmp (values[2], "") == 0);
        c_strv_free (values, valueCount);
        assert (c_key_file_get_string_list (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("list"),
                                            &values, NULL) == 0 &&
                c_strv_length ((const char* const*)values) == 3 && strcmp (values[0], "a;b") == 0);
        c_strfreev (values);
        assert (c_key_file_set_string_list (keyFile, c_string_view_from_cstr ("new"),
                                            c_string_view_from_cstr ("escaped-list"), (const char* const*)escapedList,
                                            4) == 0);
        assert (c_key_file_get_string_list (keyFile, c_string_view_from_cstr ("new"),
                                            c_string_view_from_cstr ("escaped-list"), &values, &valueCount) == 0 &&
                valueCount == 4);
        assert (strcmp (values[0], "line\nbreak") == 0 && strcmp (values[1], "tab\tvalue") == 0 &&
                strcmp (values[2], "carriage\rreturn") == 0 && strcmp (values[3], "space value") == 0);
        c_strv_free (values, valueCount);
        {
            const char* localized[] = {"bonjour", "salut"};

            assert (c_key_file_set_locale_string_list (keyFile, c_string_view_from_cstr ("new"),
                                                       c_string_view_from_cstr ("greeting"),
                                                       c_string_view_from_cstr ("fr"), localized, 2) == 0);
            assert (c_key_file_get_locale_string_list (keyFile, c_string_view_from_cstr ("new"),
                                                       c_string_view_from_cstr ("greeting"),
                                                       c_string_view_from_cstr ("fr"), &values, &valueCount) == 0 &&
                    valueCount == 2 && strcmp (values[0], "bonjour") == 0 && strcmp (values[1], "salut") == 0);
            c_strv_free (values, valueCount);
            assert (c_key_file_get_locale_string_list (keyFile, c_string_view_from_cstr ("new"),
                                                       c_string_view_from_cstr ("greeting"),
                                                       c_string_view_from_cstr ("fr"), &values, NULL) == 0 &&
                    c_strv_length ((const char* const*)values) == 2 && strcmp (values[0], "bonjour") == 0);
            c_strfreev (values);
        }
        assert (c_key_file_set_boolean_list (keyFile, c_string_view_from_cstr ("new"),
                                             c_string_view_from_cstr ("flags"), flags, 3) == 0);
        assert (c_key_file_get_boolean_list (keyFile, c_string_view_from_cstr ("new"),
                                             c_string_view_from_cstr ("flags"), &flagValues, &flagCount) == 0 &&
                flagCount == 3 && flagValues[0] && !flagValues[1] && flagValues[2]);
        c_free (flagValues);
        assert (c_key_file_get_boolean_list (keyFile, c_string_view_from_cstr ("new"),
                                             c_string_view_from_cstr ("flags"), &flagValues, NULL) == 0 &&
                flagValues[0] && !flagValues[1] && flagValues[2]);
        c_free (flagValues);
        assert (c_key_file_set_double_list (keyFile, c_string_view_from_cstr ("new"),
                                            c_string_view_from_cstr ("ratios"), ratios, 3) == 0);
        assert (c_key_file_get_double_list (keyFile, c_string_view_from_cstr ("new"),
                                            c_string_view_from_cstr ("ratios"), &ratioValues, &ratioCount) == 0 &&
                ratioCount == 3 && fabs (ratioValues[0] - 1.25) < 0.000001 && fabs (ratioValues[1] + 0.5) < 0.000001 &&
                fabs (ratioValues[2] - 3.0) < 0.000001);
        c_free (ratioValues);
        assert (c_key_file_get_double_list (keyFile, c_string_view_from_cstr ("new"),
                                            c_string_view_from_cstr ("ratios"), &ratioValues, NULL) == 0 &&
                fabs (ratioValues[0] - 1.25) < 0.000001 && fabs (ratioValues[1] + 0.5) < 0.000001 &&
                fabs (ratioValues[2] - 3.0) < 0.000001);
        c_free (ratioValues);
        assert (c_key_file_set_uint64_list (keyFile, c_string_view_from_cstr ("new"),
                                            c_string_view_from_cstr ("unsigned-numbers"), unsignedNumbers, 2) == 0);
        assert (c_key_file_get_uint64_list (keyFile, c_string_view_from_cstr ("new"),
                                            c_string_view_from_cstr ("unsigned-numbers"), &unsignedNumberValues,
                                            &unsignedNumberCount) == 0 &&
                unsignedNumberCount == 2 && unsignedNumberValues[0] == 0 && unsignedNumberValues[1] == UINT64_MAX);
        c_free (unsignedNumberValues);
        assert (c_key_file_get_uint64_list (keyFile, c_string_view_from_cstr ("new"),
                                            c_string_view_from_cstr ("unsigned-numbers"), &unsignedNumberValues,
                                            NULL) == 0 &&
                unsignedNumberValues[0] == 0 && unsignedNumberValues[1] == UINT64_MAX);
        c_free (unsignedNumberValues);
        assert (c_key_file_set_int64_list (keyFile, c_string_view_from_cstr ("new"),
                                           c_string_view_from_cstr ("numbers"), numbers, 3) == 0);
        assert (c_key_file_get_int64_list (keyFile, c_string_view_from_cstr ("new"),
                                           c_string_view_from_cstr ("numbers"), &numberValues, &numberCount) == 0 &&
                numberCount == 3 && numberValues[0] == -7 && numberValues[1] == 0 && numberValues[2] == 42);
        c_free (numberValues);
        assert (c_key_file_get_int64_list (keyFile, c_string_view_from_cstr ("new"),
                                           c_string_view_from_cstr ("numbers"), &numberValues, NULL) == 0 &&
                numberValues[0] == -7 && numberValues[1] == 0 && numberValues[2] == 42);
        c_free (numberValues);
        assert (c_key_file_set_int32_list (keyFile, c_string_view_from_cstr ("new"),
                                           c_string_view_from_cstr ("small-numbers"), smallNumbers, 3) == 0);
        assert (c_key_file_get_int32_list (keyFile, c_string_view_from_cstr ("new"),
                                           c_string_view_from_cstr ("small-numbers"), &smallNumberValues,
                                           &smallNumberCount) == 0 &&
                smallNumberCount == 3 && smallNumberValues[0] == INT32_MIN && smallNumberValues[1] == 0 &&
                smallNumberValues[2] == INT32_MAX);
        c_free (smallNumberValues);
        assert (c_key_file_get_int32_list (keyFile, c_string_view_from_cstr ("new"),
                                           c_string_view_from_cstr ("small-numbers"), &smallNumberValues, NULL) == 0 &&
                smallNumberValues[0] == INT32_MIN && smallNumberValues[1] == 0 && smallNumberValues[2] == INT32_MAX);
        c_free (smallNumberValues);
        assert (c_key_file_set_integer_list (keyFile, c_string_view_from_cstr ("new"),
                                             c_string_view_from_cstr ("integer-numbers"), (const int32_t[]){-1, 0, 1},
                                             3) == 0);
        smallNumberValues = NULL;
        assert (c_key_file_get_integer_list (keyFile, c_string_view_from_cstr ("new"),
                                             c_string_view_from_cstr ("integer-numbers"), &smallNumberValues,
                                             &smallNumberCount) == 0 &&
                smallNumberCount == 3 && smallNumberValues[2] == 1);
        c_free (smallNumberValues);
        smallNumberValues = NULL;
        assert (c_key_file_get_integer_list (keyFile, c_string_view_from_cstr ("new"),
                                             c_string_view_from_cstr ("integer-numbers"), &smallNumberValues,
                                             NULL) == 0 &&
                smallNumberValues[0] == -1 && smallNumberValues[2] == 1);
        c_free (smallNumberValues);
        assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("new"), c_string_view_from_cstr ("overflow"),
                                       c_string_view_from_cstr ("2147483648")) == 0);
        smallNumberValues = NULL;
        smallNumberCount = 99;
        errno = 0;
        assert (c_key_file_get_int32_list (keyFile, c_string_view_from_cstr ("new"),
                                           c_string_view_from_cstr ("overflow"), &smallNumberValues,
                                           &smallNumberCount) == -1 &&
                errno == ERANGE && smallNumberValues == NULL && smallNumberCount == 99);
    }
    assert (c_key_file_to_data (keyFile, &data, &size) == 0);
    {
        char* startGroup = NULL;
        assert (c_key_file_get_start_group (keyFile, &startGroup) == 0 && strcmp (startGroup, "group") == 0);
        c_free (startGroup);
    }
    assert (size ==
            strlen ("# comment\n[group]\nkey=updated\n[new]\nanswer=42\nenabled=true\ncount=42\nsmall=-"
                    "2147483648\ninteger=456\nvalue=raw\nunsigned=18446744073709551615\nratio=1."
                    "25\nlist=a\\;b;c\\\\d;\nescaped-list=line\\nbreak;tab\\tvalue;carriage\\rreturn;space\\svalue\n"
                    "greeting[fr]=bonjour;salut\nflags=true;false;true\nratios=1.25;-0.5;3\n"
                    "unsigned-numbers=0;18446744073709551615\n"
                    "numbers=-7;0;42\n"
                    "small-numbers=-2147483648;0;2147483647\n"
                    "integer-numbers=-1;0;1\n"
                    "overflow=2147483648\n"));
    assert (
        strcmp (data,
                "# comment\n[group]\nkey=updated\n[new]\nanswer=42\nenabled=true\ncount=42\nsmall=-2147483648\ninteger="
                "456\nvalue=raw\nunsigned="
                "18446744073709551615\nratio=1.25\nlist="
                "a\\;b;c\\\\d;\nescaped-list=line\\nbreak;tab\\tvalue;carriage\\rreturn;space\\svalue\n"
                "greeting[fr]=bonjour;salut\nflags=true;false;true\nratios=1.25;-0.5;3\n"
                "unsigned-numbers=0;18446744073709551615\n"
                "numbers=-7;0;42\n"
                "small-numbers=-2147483648;0;2147483647\n"
                "integer-numbers=-1;0;1\n"
                "overflow=2147483648\n") == 0);
    c_free (data);
    assert (c_key_file_set_locale_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("title"),
                                          c_string_view_from_cstr ("en"), c_string_view_from_cstr ("English")) == 0);
    assert (c_key_file_get_locale_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("title"),
                                          c_string_view_from_cstr ("en"), &value) == 0 &&
            strcmp (value, "English") == 0);
    c_free (value);
    assert (c_key_file_set_locale_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("title"),
                                          c_string_view_from_cstr ("zh"), c_string_view_from_cstr ("中文")) == 0);
    assert (c_key_file_get_locale_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("title"),
                                          c_string_view_from_cstr ("zh_CN.UTF-8"), &value) == 0 &&
            strcmp (value, "中文") == 0);
    c_free (value);
    assert (c_key_file_get_locale_for_key (keyFile, c_string_view_from_cstr ("group"),
                                           c_string_view_from_cstr ("title"), c_string_view_from_cstr ("zh_CN.UTF-8"),
                                           &value) == 0 &&
            strcmp (value, "zh") == 0);
    c_free (value);
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("fallback"),
                                   c_string_view_from_cstr ("plain")) == 0);
    assert (c_key_file_get_locale_for_key (keyFile, c_string_view_from_cstr ("group"),
                                           c_string_view_from_cstr ("fallback"),
                                           c_string_view_from_cstr ("fr_CA.UTF-8"), &value) == 0 &&
            strcmp (value, "C") == 0);
    c_free (value);
    assert (c_key_file_set_locale_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("base"),
                                          c_string_view_from_cstr ("C"),
                                          c_string_view_from_cstr ("untranslated")) == 0);
    assert (c_key_file_get_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("base"),
                                   &value) == 0 &&
            strcmp (value, "untranslated") == 0);
    c_free (value);
    assert (!c_key_file_has_key (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("base[C]")));
    assert (c_key_file_get_locale_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("base"),
                                          c_string_view_from_cstr ("C"), &value) == 0 &&
            strcmp (value, "untranslated") == 0);
    c_free (value);
    assert (c_key_file_get_locale_for_key (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("base"),
                                           c_string_view_from_cstr ("C"), &value) == 0 &&
            strcmp (value, "C") == 0);
    c_free (value);
    {
        const char* cList[] = {"root", "list"};
        char**      cValues;
        size_t      cCount;

        assert (c_key_file_set_locale_string_list (keyFile, c_string_view_from_cstr ("group"),
                                                   c_string_view_from_cstr ("base-list"), c_string_view_from_cstr ("C"),
                                                   cList, 2) == 0);
        assert (c_key_file_get_string_list (keyFile, c_string_view_from_cstr ("group"),
                                            c_string_view_from_cstr ("base-list"), &cValues, &cCount) == 0 &&
                cCount == 2 && strcmp (cValues[0], "root") == 0 && strcmp (cValues[1], "list") == 0);
        c_strv_free (cValues, cCount);
        assert (c_key_file_get_locale_string_list (keyFile, c_string_view_from_cstr ("group"),
                                                   c_string_view_from_cstr ("base-list"), c_string_view_from_cstr ("C"),
                                                   &cValues, &cCount) == 0 &&
                cCount == 2 && strcmp (cValues[0], "root") == 0 && strcmp (cValues[1], "list") == 0);
        c_strv_free (cValues, cCount);
    }
    assert (c_key_file_remove_group (keyFile, c_string_view_from_cstr ("new")) == 0);
    assert (!c_key_file_has_group (keyFile, c_string_view_from_cstr ("new")));
    c_key_file_free (keyFile);
}

static void test_key_file_comments (void)
{
    CKeyFile* keyFile = c_key_file_new ();
    char*     comment = NULL;
    char*     data = NULL;
    size_t    size = 0;

    assert (keyFile != NULL);
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                   c_string_view_from_cstr ("value")) == 0);
    assert (c_key_file_set_comment (keyFile, c_string_view_from_cstr ("group"), (CStringView){NULL, 0},
                                    c_string_view_from_cstr ("group comment")) == 0);
    assert (c_key_file_set_comment (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                    c_string_view_from_cstr ("key comment\nsecond line")) == 0);
    assert (c_key_file_get_comment (keyFile, c_string_view_from_cstr ("group"), (CStringView){NULL, 0}, &comment) ==
                0 &&
            strcmp (comment, "group comment") == 0);
    c_free (comment);
    assert (c_key_file_get_comment (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                    &comment) == 0 &&
            strcmp (comment, "key comment\nsecond line") == 0);
    c_free (comment);
    assert (c_key_file_to_data (keyFile, &data, &size) == 0 && strstr (data, "# group comment\n[group]\n") != NULL &&
            strstr (data, "# key comment\n# second line\nkey=value\n") != NULL);
    c_free (data);
    assert (c_key_file_remove_comment (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key")) ==
            0);
    assert (c_key_file_remove_comment (keyFile, c_string_view_from_cstr ("group"), (CStringView){NULL, 0}) == 0);
    assert (c_key_file_set_comment (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                    c_string_view_from_cstr ("temporary")) == 0);
    assert (c_key_file_set_comment (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                    (CStringView){NULL, 0}) == 0);
    errno = 0;
    assert (c_key_file_get_comment (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("key"),
                                    &comment) == -1 &&
            errno == ENOENT);
    c_key_file_free (keyFile);
}

static void test_key_file_errors (void)
{
    CKeyFile* keyFile = c_key_file_new ();
    size_t    offset = 0;
    char*     value = NULL;
    assert (keyFile != NULL);
    errno = 0;
    assert (c_key_file_remove_group (keyFile, c_string_view_from_cstr ("missing")) == -1 && errno == ENOENT);
    errno = 0;
    assert (c_key_file_remove_key (keyFile, c_string_view_from_cstr ("missing"), c_string_view_from_cstr ("key")) ==
                -1 &&
            errno == ENOENT);
    {
        char*  sentinel = NULL;
        char** values = &sentinel;
        size_t count = 17;

        errno = 0;
        assert (c_key_file_get_keys (keyFile, c_string_view_from_cstr ("missing"), &values, &count) == -1 &&
                errno == ENOENT && values == &sentinel && count == 17);
    }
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
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("double"),
                                   c_string_view_from_cstr ("not-a-double")) == 0);
    {
        double typedValue = 3.5;

        errno = 0;
        assert (c_key_file_get_double (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("double"),
                                       &typedValue) == -1 &&
                errno == EINVAL && typedValue == 3.5);
    }
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("list"),
                                   c_string_view_from_cstr ("broken\\")) == 0);
    {
        char*  sentinel = NULL;
        char** values = &sentinel;
        size_t count = 17;

        errno = 0;
        assert (c_key_file_get_string_list (keyFile, c_string_view_from_cstr ("group"),
                                            c_string_view_from_cstr ("list"), &values, &count) == -1 &&
                errno == EILSEQ && values == &sentinel && count == 17);
    }
    assert (c_key_file_set_string (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("list"),
                                   c_string_view_from_cstr ("bad\\q")) == 0);
    {
        char*  sentinel = NULL;
        char** values = &sentinel;
        size_t count = 17;

        errno = 0;
        assert (c_key_file_get_string_list (keyFile, c_string_view_from_cstr ("group"),
                                            c_string_view_from_cstr ("list"), &values, &count) == -1 &&
                errno == EILSEQ && values == &sentinel && count == 17);
    }
    assert (c_key_file_set_string_list (keyFile, c_string_view_from_cstr ("group"), c_string_view_from_cstr ("empty"),
                                        NULL, 0) == 0);
    {
        char** values;
        size_t count;

        assert (c_key_file_get_string_list (keyFile, c_string_view_from_cstr ("group"),
                                            c_string_view_from_cstr ("empty"), &values, &count) == 0 &&
                count == 1 && strcmp (values[0], "") == 0);
        c_strv_free (values, count);
    }
    assert (c_key_file_set_list_separator (keyFile, '|') == 0);
    assert (c_key_file_set_string_list (keyFile, c_string_view_from_cstr ("group"),
                                        c_string_view_from_cstr ("custom-list"), (const char*[]){"a|b", "c\\d"},
                                        2) == 0);
    {
        char** values;
        size_t count;
        assert (c_key_file_get_string_list (keyFile, c_string_view_from_cstr ("group"),
                                            c_string_view_from_cstr ("custom-list"), &values, &count) == 0 &&
                count == 2 && strcmp (values[0], "a|b") == 0 && strcmp (values[1], "c\\d") == 0);
        c_strv_free (values, count);
    }
    errno = 0;
    assert (c_key_file_set_list_separator (keyFile, '\\') == -1 && errno == EINVAL);
    c_key_file_free (keyFile);
}

int main (void)
{
    assert (c_key_file_error_from_errno (0) == C_KEY_FILE_ERROR_NONE);
    assert (c_key_file_error_from_errno (ENOENT) == C_KEY_FILE_ERROR_NOT_FOUND);
    test_key_file_round_trip ();
    test_key_file_comments ();
    test_key_file_errors ();
    test_key_file_file_io ();
    test_key_file_format_preservation ();
    return 0;
}
