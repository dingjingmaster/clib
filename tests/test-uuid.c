#include <clib/uuid.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

int main (void)
{
    CUuid    uuid;
    CUuid    first;
    CUuid    second;
    CUuid    beforeInvalid;
    CUuid    nil = {{0}};
    CRandom* firstRandom = c_random_new (7);
    CRandom* secondRandom = c_random_new (7);
    char     text[C_UUID_STRING_SIZE];

    assert (firstRandom != NULL && secondRandom != NULL);
    assert (c_uuid_parse (c_string_view_from_cstr ("550e8400-e29b-41d4-a716-446655440000"), &uuid) == 0);
    beforeInvalid = uuid;
    assert (c_uuid_equal (&uuid, &uuid));
    first = uuid;
    first.bytes[0] ^= 1;
    assert (!c_uuid_equal (&uuid, &first));
    assert (c_uuid_compare (&uuid, &uuid) == 0);
    assert (c_uuid_compare (&first, &uuid) < 0);
    assert (c_uuid_compare (&uuid, &first) > 0);
    assert (c_uuid_hash (&uuid) == c_uuid_hash (&beforeInvalid));
    assert (c_uuid_format (&uuid, text, sizeof (text)) == 0);
    assert (strcmp (text, "550e8400-e29b-41d4-a716-446655440000") == 0);
    {
        bool isNil;

        assert (c_uuid_is_nil (&nil, &isNil) == 0 && isNil);
        assert (c_uuid_is_nil (&uuid, &isNil) == 0 && !isNil);
        errno = 0;
        assert (c_uuid_is_nil (NULL, &isNil) == -1 && errno == EINVAL);
    }
    errno = 0;
    assert (!c_uuid_equal (NULL, &uuid) && errno == EINVAL);
    errno = 0;
    assert (c_uuid_compare (NULL, &uuid) == 0 && errno == EINVAL);
    errno = 0;
    assert (c_uuid_hash (NULL) == 0 && errno == EINVAL);
    assert (c_uuid_generate_v4 (firstRandom, &first) == 0);
    assert (c_uuid_generate_v4 (secondRandom, &second) == 0);
    assert (memcmp (&first, &second, sizeof (first)) == 0);
    assert ((first.bytes[6] & 0xf0) == 0x40 && (first.bytes[8] & 0xc0) == 0x80);
    errno = 0;
    assert (c_uuid_parse (c_string_view_from_cstr ("550e8400-e29b-41d4-a716-44665544000"), &uuid) == -1 &&
            errno == EINVAL);
    assert (memcmp (&uuid, &beforeInvalid, sizeof (uuid)) == 0);
    errno = 0;
    assert (c_uuid_format (&uuid, text, 36) == -1 && errno == ERANGE);
    c_random_free (firstRandom);
    c_random_free (secondRandom);
    return 0;
}
