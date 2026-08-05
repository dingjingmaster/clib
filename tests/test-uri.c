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
    {
        char*  owned = NULL;
        size_t ownedSize = 0;

        assert (c_uri_escape_string (c_string_view_from_cstr ("a b/"), &owned, &ownedSize) == 0 && ownedSize == 8 &&
                strcmp (owned, "a%20b%2F") == 0);
        c_free (owned);
        assert (c_uri_unescape_string (c_string_view_from_cstr ("a%20b%2F"), &owned, &ownedSize) == 0 &&
                ownedSize == 4 && strcmp (owned, "a b/") == 0);
        c_free (owned);
    }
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
    {
        CUriObject*        object;
        CUriObject*        copy;
        CUriObject*        resolved;
        const CUri*        view;
        CStringView        path;
        CStringView        key;
        CStringView        value;
        CStringView        user;
        CStringView        password;
        CStringView        authParams;
        CStringView        scheme;
        CStringView        host;
        CStringView        queryView;
        CStringView        fragmentView;
        char*              decodedUser;
        char*              decodedPassword;
        char*              decodedHost;
        CUriAuthority      authority;
        CUriQueryIterator* query;
        bool               present;
        bool               hasValue;
        bool               hasParameter;
        char*              splitScheme;
        char*              splitUserInfo;
        char*              splitHost;
        char*              splitPath;
        char*              splitQuery;
        char*              splitFragment;
        char*              serialized;
        size_t             serializedSize;
        int                splitPort;

        object = c_uri_object_new (c_string_view_from_cstr ("https://example.test/a%20b?q=1"), &errorOffset);
        assert (object != NULL);
        assert (c_uri_object_get_flags (object) == C_URI_FLAGS_NONE);
        assert (c_uri_error_quark () != C_QUARK_INVALID && c_uri_object_ref (object) == object);
        assert (c_uri_split (c_string_view_from_cstr ("https://alice:secret@example.test:443/a%20b?q=1#top"),
                             C_URI_FLAGS_NONE, &splitScheme, &splitUserInfo, &splitHost, &splitPort, &splitPath,
                             &splitQuery, &splitFragment, &errorOffset) == 0);
        assert (strcmp (splitScheme, "https") == 0 && strcmp (splitUserInfo, "alice:secret") == 0 &&
                strcmp (splitHost, "example.test") == 0 && splitPort == 443 && strcmp (splitPath, "/a%20b") == 0 &&
                strcmp (splitQuery, "q=1") == 0 && strcmp (splitFragment, "top") == 0);
        c_free (splitScheme);
        c_free (splitUserInfo);
        c_free (splitHost);
        c_free (splitPath);
        c_free (splitQuery);
        c_free (splitFragment);
        assert (c_uri_object_get_view (object, &view) == 0 && view->hasScheme);
        assert (c_uri_object_get_authority (object, &authority) == 0 && !authority.hasPort &&
                c_string_view_equal (authority.host, c_string_view_from_cstr ("example.test")));
        assert (c_uri_object_get_scheme (object, &scheme, &present) == 0 && present &&
                c_string_view_equal (scheme, c_string_view_from_cstr ("https")));
        assert (c_uri_object_get_host (object, &host, &present) == 0 && present &&
                c_string_view_equal (host, c_string_view_from_cstr ("example.test")));
        assert (c_uri_object_get_port (object, -1) == -1);
        assert (c_uri_object_get_user (object, &user, &present) == 0 && !present);
        assert (c_uri_object_get (object, C_URI_COMPONENT_PATH, &path, &present) == 0 && present &&
                c_string_view_equal (path, c_string_view_from_cstr ("/a%20b")));
        assert (c_uri_object_get_path (object, &path, &present) == 0 && present &&
                c_string_view_equal (path, c_string_view_from_cstr ("/a%20b")));
        assert (c_uri_object_get_query (object, &queryView, &present) == 0 && present &&
                c_string_view_equal (queryView, c_string_view_from_cstr ("q=1")));
        assert (c_uri_object_get_fragment (object, &fragmentView, &present) == 0 && !present);
        query = c_uri_query_iterator_new (object);
        assert (query != NULL && c_uri_query_iterator_next (query, &key, &value, &hasValue, &hasParameter) == 0 &&
                hasParameter && hasValue && c_string_view_equal (key, c_string_view_from_cstr ("q")) &&
                c_string_view_equal (value, c_string_view_from_cstr ("1")));
        assert (c_uri_query_iterator_next (query, &key, &value, &hasValue, &hasParameter) == 0 && !hasParameter);
        c_uri_query_iterator_free (query);
        c_uri_object_unref (object);
        copy = c_uri_object_copy (object);
        assert (copy != NULL && c_uri_object_to_string (copy, &serialized, &serializedSize) == 0 &&
                strcmp (serialized, "https://example.test/a%20b?q=1") == 0);
        c_free (serialized);
        resolved = c_uri_object_resolve (object, c_string_view_from_cstr ("../next#frag"), &errorOffset);
        assert (resolved != NULL && c_uri_object_to_string (resolved, &serialized, &serializedSize) == 0 &&
                strcmp (serialized, "https://example.test/next#frag") == 0);
        c_free (serialized);
        c_uri_object_free (resolved);
        c_uri_object_free (copy);
        c_uri_object_free (object);

        object = c_uri_build (C_URI_FLAGS_NONE, c_string_view_from_cstr ("https"),
                              c_string_view_from_cstr ("alice:secret;token"), c_string_view_from_cstr ("example.test"),
                              443, c_string_view_from_cstr ("/index"), c_string_view_from_cstr ("a=1"),
                              c_string_view_from_cstr ("top"));
        assert (object != NULL);
        assert (c_uri_object_get_user (object, &user, &present) == 0 && present &&
                c_string_view_equal (user, c_string_view_from_cstr ("alice")));
        assert (c_uri_object_get_password (object, &password, &present) == 0 && present &&
                c_string_view_equal (password, c_string_view_from_cstr ("secret")));
        assert (c_uri_object_get_auth_params (object, &authParams, &present) == 0 && present &&
                c_string_view_equal (authParams, c_string_view_from_cstr ("token")));
        assert (c_uri_object_dup_user (object, &decodedUser, &serializedSize) == 0 &&
                strcmp (decodedUser, "alice") == 0);
        c_free (decodedUser);
        assert (c_uri_object_dup_password (object, &decodedPassword, &serializedSize) == 0 &&
                strcmp (decodedPassword, "secret") == 0);
        c_free (decodedPassword);
        c_uri_object_free (object);
        assert (c_uri_join_to_string (C_URI_FLAGS_NONE, c_string_view_from_cstr ("https"),
                                      c_string_view_from_cstr ("alice:secret"),
                                      c_string_view_from_cstr ("example.test"), -1, c_string_view_from_cstr ("/a b"),
                                      c_string_view_from_cstr ("q=a b"), c_string_view_from_cstr ("top part"),
                                      &serialized, &serializedSize) == 0);
        assert (strcmp (serialized, "https://alice:secret@example.test/a%20b?q=a%20b#top%20part") == 0);
        c_free (serialized);
        assert (c_uri_resolve_relative_to_string (c_string_view_from_cstr ("https://example.test/base/dir/file"),
                                                  c_string_view_from_cstr ("../next?q=1"), &serialized, &serializedSize,
                                                  &errorOffset) == 0);
        assert (strcmp (serialized, "https://example.test/base/next?q=1") == 0);
        c_free (serialized);
        object =
            c_uri_build (C_URI_FLAGS_NONE, c_string_view_from_cstr ("https"), c_string_view_from_cstr ("alice:secret"),
                         c_string_view_from_cstr ("example.test"), -1, c_string_view_from_cstr ("/a b"),
                         c_string_view_from_cstr ("q=a b"), c_string_view_from_cstr ("top part"));
        assert (object != NULL && c_uri_object_to_string (object, &serialized, &serializedSize) == 0 &&
                strcmp (serialized, "https://alice:secret@example.test/a%20b?q=a%20b#top%20part") == 0);
        c_free (serialized);
        c_uri_object_free (object);
        object = c_uri_build (C_URI_FLAGS_ENCODED, c_string_view_from_cstr ("https"),
                              c_string_view_from_cstr ("alice%3Asecret"), c_string_view_from_cstr ("example.test"), -1,
                              c_string_view_from_cstr ("/a%20b"), c_string_view_from_cstr ("q=a%20b"),
                              c_string_view_from_cstr ("top%20part"));
        assert (object != NULL && c_uri_object_to_string (object, &serialized, &serializedSize) == 0 &&
                strcmp (serialized, "https://alice%3Asecret@example.test/a%20b?q=a%20b#top%20part") == 0);
        c_free (serialized);
        c_uri_object_free (object);
        object = c_uri_build (C_URI_FLAGS_SCHEME_NORMALIZE, c_string_view_from_cstr ("HTTPS"), (CStringView){NULL, 0},
                              c_string_view_from_cstr ("example.test"), -1, c_string_view_from_cstr ("/"),
                              (CStringView){NULL, 0}, (CStringView){NULL, 0});
        assert (object != NULL && c_uri_object_get_flags (object) == C_URI_FLAGS_SCHEME_NORMALIZE);
        assert (c_uri_object_get_view (object, &view) == 0 &&
                c_string_view_equal (view->scheme, c_string_view_from_cstr ("https")));
        c_uri_object_free (object);
        object = c_uri_build (C_URI_FLAGS_NONE, c_string_view_from_cstr ("https"), (CStringView){NULL, 0},
                              c_string_view_from_cstr ("exa mple.test"), -1, c_string_view_from_cstr ("/"),
                              (CStringView){NULL, 0}, (CStringView){NULL, 0});
        assert (object != NULL && c_uri_object_to_string (object, &serialized, &serializedSize) == 0 &&
                strcmp (serialized, "https://exa%20mple.test/") == 0);
        assert (c_uri_object_dup_host (object, &decodedHost, &serializedSize) == 0 &&
                strcmp (decodedHost, "exa mple.test") == 0);
        c_free (decodedHost);
        c_free (serialized);
        c_uri_object_free (object);
        object = c_uri_build (C_URI_FLAGS_ENCODED, c_string_view_from_cstr ("https"), (CStringView){NULL, 0},
                              c_string_view_from_cstr ("exa%20mple.test"), -1, c_string_view_from_cstr ("/"),
                              (CStringView){NULL, 0}, (CStringView){NULL, 0});
        assert (object != NULL && c_uri_object_to_string (object, &serialized, &serializedSize) == 0 &&
                strcmp (serialized, "https://exa%20mple.test/") == 0);
        c_free (serialized);
        c_uri_object_free (object);
    }
}

int main (void)
{
    test_uri_parse ();
    return 0;
}
