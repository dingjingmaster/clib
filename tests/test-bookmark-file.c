#include <clib/bookmark-file.h>
#include <clib/file.h>
#include <clib/memory.h>
#include <clib/string-util.h>
#include <clib/system-info.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_format_preservation (void)
{
    static const char source[] = "<xbel><bookmark href=\"https://example.test/a\" private=\"yes\" added=\"10\" "
                                 "modified=\"20\" visited=\"30\" mime-type=\"text/plain\"><title>A &amp; B</title>"
                                 "<description>desc</description><group>work</group><application name=\"clib\" "
                                 "exec=\"clib %u\" count=\"2\" stamp=\"123\"/></bookmark></xbel>";
    CBookmarkFile*    bookmark = c_bookmark_file_new ();
    char*             data;
    size_t            size;
    size_t            errorOffset;

    assert (bookmark != NULL);
    assert (c_bookmark_file_get_size (bookmark) == c_bookmark_file_size (bookmark));
    assert (c_bookmark_file_load (bookmark, c_string_view_from_data (source, sizeof (source) - 1), &errorOffset) == 0);
    assert (c_bookmark_file_load_from_data (bookmark, c_string_view_from_data (source, sizeof (source) - 1),
                                            &errorOffset) == 0);
    assert (c_bookmark_file_to_data (bookmark, &data, &size) == 0 && size == sizeof (source) - 1 &&
            memcmp (data, source, size) == 0);
    c_free (data);
    assert (c_bookmark_file_set_title (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                       c_string_view_from_cstr ("changed")) == 0);
    assert (c_bookmark_file_to_data (bookmark, &data, &size) == 0 && strstr (data, "changed") != NULL);
    c_free (data);
    c_bookmark_file_free (bookmark);
}

static void test_copy (void)
{
    CBookmarkFile* bookmark = c_bookmark_file_new ();
    CBookmarkFile* copy;
    char*          title;

    assert (bookmark != NULL);
    errno = 0;
    assert (c_bookmark_file_load_from_data_dirs (bookmark, NULL, NULL, NULL) == -1 && errno == EINVAL);
    assert (c_bookmark_file_set_title (bookmark, c_string_view_from_cstr ("https://example.test/copy"),
                                       c_string_view_from_cstr ("original")) == 0);
    copy = c_bookmark_file_copy (bookmark);
    assert (copy != NULL);
    assert (c_bookmark_file_set_title (copy, c_string_view_from_cstr ("https://example.test/copy"),
                                       c_string_view_from_cstr ("changed")) == 0);
    assert (c_bookmark_file_get_title (bookmark, c_string_view_from_cstr ("https://example.test/copy"), &title) == 0);
    assert (strcmp (title, "original") == 0);
    c_free (title);
    c_bookmark_file_free (copy);
    c_bookmark_file_free (bookmark);
}
#include <string.h>

int main (void)
{
    assert (c_bookmark_file_error_from_errno (0) == C_BOOKMARK_FILE_ERROR_NONE);
    assert (c_bookmark_file_error_from_errno (EILSEQ) == C_BOOKMARK_FILE_ERROR_PARSE);
    test_format_preservation ();
    test_copy ();
    CBookmarkFile* bookmark = c_bookmark_file_new ();
    char*          title;
    char*          data;
    size_t         size;
    size_t         errorOffset;
    CDateTime      dateTime;
    CDateTime      restoredDateTime;
    CDateTime      applicationStamp;
    CDateTime      restoredApplicationStamp;
    assert (bookmark != NULL);
    assert (c_bookmark_file_set_title (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                       c_string_view_from_cstr ("A & B")) == 0);
    assert (c_bookmark_file_set_description (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                             c_string_view_from_cstr ("desc")) == 0);
    assert (c_bookmark_file_set_mime_type (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                           c_string_view_from_cstr ("text/plain")) == 0);
    assert (c_bookmark_file_set_icon (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                      c_string_view_from_cstr ("file:///tmp/icon.png"),
                                      c_string_view_from_cstr ("image/png")) == 0);
    assert (c_bookmark_file_set_icon (bookmark, c_string_view_from_cstr ("https://example.test/default-icon"),
                                      c_string_view_from_cstr ("file:///tmp/default.png"),
                                      (CStringView){NULL, 0}) == 0);
    {
        char* iconHref;
        char* iconMime;

        assert (c_bookmark_file_get_icon (bookmark, c_string_view_from_cstr ("https://example.test/default-icon"),
                                          &iconHref, &iconMime) == 0);
        assert (strcmp (iconHref, "file:///tmp/default.png") == 0 &&
                strcmp (iconMime, "application/octet-stream") == 0);
        c_free (iconHref);
        c_free (iconMime);
        assert (c_bookmark_file_get_icon (bookmark, c_string_view_from_cstr ("https://example.test/default-icon"),
                                          &iconHref, NULL) == 0);
        assert (strcmp (iconHref, "file:///tmp/default.png") == 0);
        c_free (iconHref);
        assert (c_bookmark_file_get_icon (bookmark, c_string_view_from_cstr ("https://example.test/default-icon"), NULL,
                                          &iconMime) == 0);
        assert (strcmp (iconMime, "application/octet-stream") == 0);
        c_free (iconMime);
        assert (c_bookmark_file_get_icon (bookmark, c_string_view_from_cstr ("https://example.test/default-icon"), NULL,
                                          NULL) == 0);
    }
    assert (c_bookmark_file_add_group (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                       c_string_view_from_cstr ("work")) == 0);
    {
        const char* groups[] = {"home", "favorite"};
        assert (c_bookmark_file_set_groups (bookmark, c_string_view_from_cstr ("https://example.test/a"), groups, 2) ==
                0);
        assert (!c_bookmark_file_has_group (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                            c_string_view_from_cstr ("work")));
        assert (c_bookmark_file_has_group (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                           c_string_view_from_cstr ("favorite")));
    }
    assert (c_bookmark_file_set_app_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                          c_string_view_from_cstr ("clib"), c_string_view_from_cstr ("clib %u"), 2,
                                          123) == 0);
    assert (c_bookmark_file_set_application_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                  c_string_view_from_cstr ("clib2"),
                                                  c_string_view_from_cstr ("clib2 %u"), 3, 456) == 0);
    assert (c_system_set_program_name ("bookmark-tool") == 0);
    assert (c_system_set_application_name ("Bookmark App") == 0);
    assert (c_bookmark_file_add_application (bookmark, c_string_view_from_cstr ("https://example.test/default-app"),
                                             (CStringView){NULL, 0}, c_string_view_from_cstr ("")) == 0);
    {
        char*    exec = NULL;
        unsigned count = 0;
        int64_t  stamp = 0;

        assert (c_bookmark_file_get_application_info (
                    bookmark, c_string_view_from_cstr ("https://example.test/default-app"),
                    c_string_view_from_cstr ("Bookmark App"), &exec, &count, &stamp) == 0);
        assert (strcmp (exec, "bookmark-tool %u") == 0 && count == 1 && stamp != 0);
        c_free (exec);
    }
    assert (c_system_set_application_name (NULL) == 0);
    assert (c_system_set_program_name (NULL) == 0);
    assert (c_datetime_from_unix_seconds (&applicationStamp, 789) == 0);
    assert (c_bookmark_file_set_application_info_date_time (
                bookmark, c_string_view_from_cstr ("https://example.test/a"), c_string_view_from_cstr ("clib-date"),
                c_string_view_from_cstr ("clib-date %u"), 5, &applicationStamp) == 0);
    {
        char*    exec = NULL;
        unsigned count = 0;

        assert (c_bookmark_file_get_application_info_date_time (
                    bookmark, c_string_view_from_cstr ("https://example.test/a"), c_string_view_from_cstr ("clib-date"),
                    &exec, &count, &restoredApplicationStamp) == 0);
        assert (strcmp (exec, "clib-date %u") == 0 && count == 5 &&
                restoredApplicationStamp.unixUs == applicationStamp.unixUs &&
                restoredApplicationStamp.utcOffsetSeconds == 0);
        c_free (exec);
        assert (c_bookmark_file_get_application_info_date_time (
                    bookmark, c_string_view_from_cstr ("https://example.test/a"), c_string_view_from_cstr ("clib-date"),
                    &exec, NULL, NULL) == 0);
        assert (strcmp (exec, "clib-date %u") == 0);
        c_free (exec);
        assert (c_bookmark_file_get_application_info_date_time (
                    bookmark, c_string_view_from_cstr ("https://example.test/a"), c_string_view_from_cstr ("clib-date"),
                    NULL, &count, NULL) == 0 &&
                count == 5);
        assert (c_bookmark_file_get_application_info_date_time (
                    bookmark, c_string_view_from_cstr ("https://example.test/a"), c_string_view_from_cstr ("clib-date"),
                    NULL, NULL, &restoredApplicationStamp) == 0 &&
                restoredApplicationStamp.unixUs == applicationStamp.unixUs);
        assert (c_bookmark_file_get_application_info_date_time (
                    bookmark, c_string_view_from_cstr ("https://example.test/a"), c_string_view_from_cstr ("clib-date"),
                    NULL, NULL, NULL) == 0);
    }
    assert (c_bookmark_file_set_private (bookmark, c_string_view_from_cstr ("https://example.test/a"), true) == 0);
    assert (c_bookmark_file_set_is_private (bookmark, c_string_view_from_cstr ("https://example.test/a"), true) == 0);
    assert (c_bookmark_file_set_added (bookmark, c_string_view_from_cstr ("https://example.test/a"), 10) == 0);
    assert (c_bookmark_file_set_modified (bookmark, c_string_view_from_cstr ("https://example.test/a"), 20) == 0);
    assert (c_bookmark_file_set_visited (bookmark, c_string_view_from_cstr ("https://example.test/a"), 30) == 0);
    assert (c_datetime_from_unix_seconds (&dateTime, 123456789) == 0);
    assert (c_bookmark_file_set_added_date_time (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                 &dateTime) == 0);
    assert (c_bookmark_file_get_added_date_time (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                 &restoredDateTime) == 0 &&
            restoredDateTime.unixUs == dateTime.unixUs && restoredDateTime.utcOffsetSeconds == 0);
    assert (c_bookmark_file_to_data (bookmark, &data, &size) == 0);
    assert (strstr (data, "A &amp; B") != NULL && size == strlen (data));
    c_free (data);
    assert (
        c_bookmark_file_load (
            bookmark,
            c_string_view_from_cstr ("<xbel><bookmark href=\"https://example.test/a\" private=\"yes\" "
                                     "added=\"10\" modified=\"20\" visited=\"30\" "
                                     "mime-type=\"text/plain\"><title>A &amp; B</title>"
                                     "<description>desc</description><group>work</group>"
                                     "<info><metadata><bookmark:icon href=\"file:///tmp/icon.png\" type=\"image/png\"/>"
                                     "</metadata></info>"
                                     "<application name=\"clib\" exec=\"clib %u\" count=\"2\" "
                                     "stamp=\"123\"/><application name=\"clib2\" exec=\"clib2 %u\" count=\"3\" "
                                     "stamp=\"456\"/></bookmark></xbel>"),
            &errorOffset) == 0);
    assert (c_bookmark_file_get_title (bookmark, c_string_view_from_cstr ("https://example.test/a"), &title) == 0);
    assert (strcmp (title, "A & B") == 0);
    c_free (title);
    {
        char*    mime;
        char*    iconHref;
        char*    iconMime;
        char*    exec;
        unsigned count;
        int64_t  stamp;
        int64_t  timeValue;
        char**   values;
        size_t   valueCount;
        bool     privateFlag;
        bool     privateAlias;
        assert (c_bookmark_file_get_is_private (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                &privateAlias) == 0 &&
                privateAlias);
        assert (c_bookmark_file_get_mime_type (bookmark, c_string_view_from_cstr ("https://example.test/a"), &mime) ==
                0);
        assert (strcmp (mime, "text/plain") == 0);
        c_free (mime);
        assert (c_bookmark_file_get_icon (bookmark, c_string_view_from_cstr ("https://example.test/a"), &iconHref,
                                          &iconMime) == 0);
        assert (strcmp (iconHref, "file:///tmp/icon.png") == 0 && strcmp (iconMime, "image/png") == 0);
        c_free (iconHref);
        c_free (iconMime);
        {
            CBookmarkFile* defaultIconBookmark = c_bookmark_file_new ();

            assert (defaultIconBookmark != NULL);
            assert (c_bookmark_file_load (
                        defaultIconBookmark,
                        c_string_view_from_cstr ("<xbel><bookmark href=\"https://example.test/default-loaded\">"
                                                 "<info><metadata><bookmark:icon "
                                                 "href=\"file:///tmp/default-loaded.png\"/>"
                                                 "</metadata></info></bookmark></xbel>"),
                        &errorOffset) == 0);
            assert (c_bookmark_file_get_icon (defaultIconBookmark,
                                              c_string_view_from_cstr ("https://example.test/default-loaded"),
                                              &iconHref, &iconMime) == 0);
            assert (strcmp (iconHref, "file:///tmp/default-loaded.png") == 0 &&
                    strcmp (iconMime, "application/octet-stream") == 0);
            c_free (iconHref);
            c_free (iconMime);
            c_bookmark_file_free (defaultIconBookmark);
        }
        assert (c_bookmark_file_get_app_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                              c_string_view_from_cstr ("clib"), &exec, &count, &stamp) == 0);
        assert (strcmp (exec, "clib %u") == 0 && count == 2 && stamp == 123);
        c_free (exec);
        assert (c_bookmark_file_get_app_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                              c_string_view_from_cstr ("clib"), &exec, NULL, NULL) == 0);
        assert (strcmp (exec, "clib %u") == 0);
        c_free (exec);
        assert (c_bookmark_file_get_app_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                              c_string_view_from_cstr ("clib"), NULL, &count, NULL) == 0 &&
                count == 2);
        assert (c_bookmark_file_get_app_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                              c_string_view_from_cstr ("clib"), NULL, NULL, &stamp) == 0 &&
                stamp == 123);
        assert (c_bookmark_file_get_app_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                              c_string_view_from_cstr ("clib"), NULL, NULL, NULL) == 0);
        assert (c_bookmark_file_get_application_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                      c_string_view_from_cstr ("clib2"), &exec, &count, &stamp) == 0 &&
                strcmp (exec, "clib2 %u") == 0 && count == 3 && stamp == 456);
        c_free (exec);
        assert (c_bookmark_file_add_application (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                 c_string_view_from_cstr ("clib2"),
                                                 c_string_view_from_cstr ("clib2 %u")) == 0);
        assert (c_bookmark_file_get_application_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                      c_string_view_from_cstr ("clib2"), &exec, &count, &stamp) == 0 &&
                count == 4 && stamp != 456);
        c_free (exec);
        assert (c_bookmark_file_set_application_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                      c_string_view_from_cstr ("clib2"), c_string_view_from_cstr (""),
                                                      0, 0) == 0);
        assert (!c_bookmark_file_has_application (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                  c_string_view_from_cstr ("clib2")));
        assert (c_bookmark_file_set_application_info (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                      c_string_view_from_cstr ("clib2"),
                                                      c_string_view_from_cstr ("clib2 %u"), 4, 789) == 0);
        assert (c_bookmark_file_has_group (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                           c_string_view_from_cstr ("work")));
        assert (c_bookmark_file_get_groups (bookmark, c_string_view_from_cstr ("https://example.test/a"), &values,
                                            &valueCount) == 0 &&
                valueCount == 1);
        c_strv_free (values, valueCount);
        assert (c_bookmark_file_get_groups (bookmark, c_string_view_from_cstr ("https://example.test/a"), &values,
                                            NULL) == 0 &&
                c_strv_length ((const char* const*)values) == 1);
        c_strfreev (values);
        assert (c_bookmark_file_get_applications (bookmark, c_string_view_from_cstr ("https://example.test/a"), &values,
                                                  &valueCount) == 0 &&
                valueCount == 2);
        c_strv_free (values, valueCount);
        assert (c_bookmark_file_get_applications (bookmark, c_string_view_from_cstr ("https://example.test/a"), &values,
                                                  NULL) == 0 &&
                c_strv_length ((const char* const*)values) == 2);
        c_strfreev (values);
        assert (c_bookmark_file_get_private (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                             &privateFlag) == 0 &&
                privateFlag);
        assert (c_bookmark_file_get_added (bookmark, c_string_view_from_cstr ("https://example.test/a"), &timeValue) ==
                    0 &&
                timeValue == 10);
        assert (c_bookmark_file_get_modified (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                              &timeValue) == 0 &&
                timeValue == 20);
        assert (c_bookmark_file_get_visited (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                             &timeValue) == 0 &&
                timeValue == 30);
    }
    assert (c_bookmark_file_has_item (bookmark, c_string_view_from_cstr ("https://example.test/a")));
    assert (c_bookmark_file_size (bookmark) == 1);
    {
        char** uris;
        size_t count;

        assert (c_bookmark_file_get_uris (bookmark, &uris, &count) == 0 && count == 1);
        assert (strcmp (uris[0], "https://example.test/a") == 0);
        c_strv_free (uris, count);
        assert (c_bookmark_file_get_uris (bookmark, &uris, NULL) == 0 &&
                c_strv_length ((const char* const*)uris) == 1 && strcmp (uris[0], "https://example.test/a") == 0);
        c_strfreev (uris);
    }
    assert (c_bookmark_file_remove_application (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                                c_string_view_from_cstr ("clib")) == 0);
    assert (c_bookmark_file_remove_group (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                          c_string_view_from_cstr ("work")) == 0);
    assert (c_bookmark_file_remove_item (bookmark, c_string_view_from_cstr ("https://example.test/a")) == 0);
    assert (c_bookmark_file_size (bookmark) == 0);
    assert (c_bookmark_file_add_item (bookmark, c_string_view_from_cstr ("https://example.test/a")) == 0);
    assert (c_bookmark_file_set_title (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                       c_string_view_from_cstr ("moved")) == 0);
    assert (c_bookmark_file_move_item (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                       c_string_view_from_cstr ("https://example.test/c")) == 0);
    assert (!c_bookmark_file_has_item (bookmark, c_string_view_from_cstr ("https://example.test/a")));
    assert (c_bookmark_file_get_title (bookmark, c_string_view_from_cstr ("https://example.test/c"), &title) == 0 &&
            strcmp (title, "moved") == 0);
    c_free (title);
    errno = 0;
    assert (c_bookmark_file_move_item (bookmark, c_string_view_from_cstr ("https://example.test/missing"),
                                       c_string_view_from_cstr ("https://example.test/d")) == -1 &&
            errno == ENOENT);
    {
        char*          path = NULL;
        CBookmarkFile* loaded = c_bookmark_file_new ();
        assert (loaded != NULL && c_file_create_temp (&path) == 0);
        assert (c_bookmark_file_add_item (bookmark, c_string_view_from_cstr ("https://example.test/b")) == 0);
        assert (c_bookmark_file_to_file (bookmark, path) == 0);
        assert (c_bookmark_file_load_from_file (loaded, path, &errorOffset) == 0 &&
                c_bookmark_file_has_item (loaded, c_string_view_from_cstr ("https://example.test/b")));
        c_bookmark_file_free (loaded);
        remove (path);
        c_free (path);
    }
    assert (c_bookmark_file_load (bookmark, c_string_view_from_cstr ("<xbel><bookmark></xbel>"), &errorOffset) == -1 &&
            errno == EINVAL);
    assert (c_bookmark_file_get_title (bookmark, c_string_view_from_cstr ("https://example.test/c"), &title) == 0 &&
            strcmp (title, "moved") == 0);
    c_free (title);
    assert (c_bookmark_file_move_item (bookmark, c_string_view_from_cstr ("https://example.test/c"),
                                       (CStringView){NULL, 0}) == 0);
    assert (!c_bookmark_file_has_item (bookmark, c_string_view_from_cstr ("https://example.test/c")));
    c_bookmark_file_free (bookmark);
    return 0;
}
