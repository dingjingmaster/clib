#include <clib/uuid.h>

#include <assert.h>

int main (void)
{
    CUuid uuid;
    char  text[C_UUID_STRING_SIZE];

    assert (c_uuid_parse (c_string_view_from_cstr ("00000000-0000-0000-0000-000000000000"), &uuid) == 0);
    assert (c_uuid_format (&uuid, text, sizeof (text)) == 0);
    return 0;
}
