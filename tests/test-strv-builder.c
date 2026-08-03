#include <clib/memory.h>
#include <clib/string-util.h>
#include <clib/strv-builder.h>

#include <errno.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

int main (void)
{
    CStrvBuilder*     builder;
    CStrvBuilder*     reference;
    const char* const values[] = {"two", "three"};
    char*             taken;
    char**            result = NULL;
    size_t            count = 99;

    builder = c_strv_builder_new ();
    CHECK (builder != NULL);
    reference = c_strv_builder_ref (builder);
    CHECK (reference == builder);
    CHECK (c_strv_builder_add (builder, "one") == 0);
    CHECK (c_strv_builder_add_many (builder, values, 2) == 0);
    taken = c_strdup ("four");
    CHECK (taken != NULL);
    CHECK (c_strv_builder_add_take (builder, taken) == 0);
    CHECK (c_strv_builder_end (builder, &result, &count) == 0);
    CHECK (count == 4 && result != NULL);
    CHECK (strcmp (result[0], "one") == 0 && strcmp (result[3], "four") == 0 && result[4] == NULL);
    c_strv_free (result, count);
    CHECK (c_strv_builder_add (builder, "reused") == 0);
    c_strv_builder_unref (reference);
    c_strv_builder_unref (builder);

    errno = 0;
    CHECK (c_strv_builder_add (NULL, "invalid") == -1 && errno == EINVAL);
    errno = 0;
    CHECK (c_strv_builder_end (NULL, &result, &count) == -1 && errno == EINVAL);
    return 0;
}
