#include <clib/bookmark-file.h>
#include <clib/memory.h>
#include <clib/string-util.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

int main (void)
{
    CBookmarkFile* bookmark = c_bookmark_file_new ();
    char*          title;
    char*          data;
    size_t         size;
    size_t         errorOffset;
    assert (bookmark != NULL);
    assert (c_bookmark_file_set_title (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                       c_string_view_from_cstr ("A & B")) == 0);
    assert (c_bookmark_file_set_description (bookmark, c_string_view_from_cstr ("https://example.test/a"),
                                             c_string_view_from_cstr ("desc")) == 0);
    assert (c_bookmark_file_to_data (bookmark, &data, &size) == 0);
    assert (strstr (data, "A &amp; B") != NULL && size == strlen (data));
    c_free (data);
    assert (
        c_bookmark_file_load (bookmark,
                              c_string_view_from_cstr ("<xbel><bookmark href=\"https://example.test/a\"><title>A &amp; "
                                                       "B</title><description>desc</description></bookmark></xbel>"),
                              &errorOffset) == 0);
    assert (c_bookmark_file_get_title (bookmark, c_string_view_from_cstr ("https://example.test/a"), &title) == 0);
    assert (strcmp (title, "A & B") == 0);
    c_free (title);
    assert (c_bookmark_file_has_item (bookmark, c_string_view_from_cstr ("https://example.test/a")));
    assert (c_bookmark_file_size (bookmark) == 1);
    {
        char** uris;
        size_t count;

        assert (c_bookmark_file_get_uris (bookmark, &uris, &count) == 0 && count == 1);
        assert (strcmp (uris[0], "https://example.test/a") == 0);
        c_strv_free (uris, count);
    }
    assert (c_bookmark_file_load (bookmark, c_string_view_from_cstr ("<xbel><bookmark></xbel>"), &errorOffset) == -1 &&
            errno == EINVAL);
    c_bookmark_file_free (bookmark);
    return 0;
}
