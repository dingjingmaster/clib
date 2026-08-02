#include <assert.h>
#include <errno.h>
#include <string.h>

#include <clib/memory.h>
#include <clib/uri.h>

static void test_uri_parse (void)
{
    static const char text[] = "https://user:pass@example.com/a%20b?q=1#frag";
    CUri              uri;
    size_t            errorOffset;
    char              buffer[16];
    size_t            required;

    assert (c_uri_parse (c_string_view_from_cstr (text), &uri, &errorOffset) == 0 && errorOffset == strlen (text));
    assert (c_string_view_equal (uri.scheme, c_string_view_from_cstr ("https")));
    assert (c_string_view_equal (uri.authority, c_string_view_from_cstr ("user:pass@example.com")));
    assert (c_string_view_equal (uri.path, c_string_view_from_cstr ("/a%20b")));
    assert (c_string_view_equal (uri.query, c_string_view_from_cstr ("q=1")));
    assert (c_string_view_equal (uri.fragment, c_string_view_from_cstr ("frag")));
    assert (uri.hasScheme && uri.hasAuthority && uri.hasQuery && uri.hasFragment);
    assert (c_uri_parse (c_string_view_from_cstr ("../a?x#f"), &uri, &errorOffset) == 0 && !uri.hasScheme &&
            !uri.hasAuthority && uri.hasQuery && uri.hasFragment);
    errno = 0;
    assert (c_uri_parse (c_string_view_from_cstr ("http://example.com/%G0"), &uri, &errorOffset) == -1 &&
            errno == EILSEQ && errorOffset == 19);
    assert (c_uri_percent_decode (c_string_view_from_cstr ("a%20b"), buffer, sizeof (buffer), &required) == 0 &&
            required == 3 && memcmp (buffer, "a b", required) == 0);
    assert (c_uri_percent_encode (c_string_view_from_cstr ("a b/"), buffer, sizeof (buffer), &required) == 0 &&
            required == 8 && memcmp (buffer, "a%20b%2F", required) == 0);
    errno = 0;
    assert (c_uri_percent_decode (c_string_view_from_cstr ("%"), buffer, sizeof (buffer), &required) == -1 &&
            errno == EILSEQ);
    errno = 0;
    assert (c_uri_percent_encode (c_string_view_from_cstr ("a b"), buffer, 2, &required) == -1 && errno == ERANGE &&
            required == 5);
    {
        char*  serialized;
        size_t serializedSize;

        assert (c_uri_parse (c_string_view_from_cstr ("https://example.test/a?x=1#top"), &uri, &errorOffset) == 0);
        assert (c_uri_to_string (&uri, &serialized, &serializedSize) == 0);
        assert (serializedSize == strlen ("https://example.test/a?x=1#top") &&
                strcmp (serialized, "https://example.test/a?x=1#top") == 0);
        c_free (serialized);
    }
}

int main (void)
{
    test_uri_parse ();
    return 0;
}
