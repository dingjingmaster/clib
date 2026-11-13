#include <clib/json.h>
#include <clib/memory.h>
#include <clib/string-view.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf (stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition);                       \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

static int test_standard_json (void)
{
    const char*    text = "{\"name\":\"clib\",\"enabled\":true,\"count\":3,\"users\":[{\"id\":1},{\"id\":2}]}";
    CStringView    input = c_string_view_from_cstr (text);
    CJsonDocument* document;
    CJsonValue*    root;
    CJsonValue*    value;
    int64_t        count;
    char*          output;
    size_t         outputSize;

    document = c_json_document_new_from_data (input, C_JSON_PARSE_NONE, NULL);
    CHECK (document != NULL);
    root = c_json_document_root (document);
    CHECK (root != NULL && c_json_value_type (root) == C_JSON_TYPE_OBJECT);
    value = c_json_object_get (root, c_string_view_from_cstr ("name"));
    CHECK (value != NULL && c_json_value_type (value) == C_JSON_TYPE_STRING);
    CHECK (c_string_view_equal (c_json_value_get_string (value), c_string_view_from_cstr ("clib")));
    value = c_json_object_get (root, c_string_view_from_cstr ("enabled"));
    CHECK (value != NULL && c_json_value_get_bool (value));
    value = c_json_object_get (root, c_string_view_from_cstr ("count"));
    CHECK (value != NULL && c_json_value_get_int64 (value, &count) == 0 && count == 3);
    value = c_json_pointer_get (root, c_string_view_from_cstr ("/users/1/id"));
    CHECK (value != NULL && c_json_value_get_int64 (value, &count) == 0 && count == 2);
    value = c_json_object_get (root, c_string_view_from_cstr ("users"));
    CHECK (value != NULL && c_json_array_size (value) == 2);
    CHECK (c_json_array_get (value, 2) == NULL);

    output = c_json_document_to_data (document, C_JSON_WRITE_NONE, &outputSize);
    CHECK (output != NULL && outputSize != 0 && strstr (output, "\"name\":\"clib\"") != NULL);
    c_free (output);
    c_json_document_free (document);
    return 0;
}

static int test_invalid_json (void)
{
    size_t         errorOffset = SIZE_MAX;
    CJsonDocument* document = c_json_document_new_from_data (
        c_string_view_from_cstr ("{\"name\":}"), C_JSON_PARSE_NONE, &errorOffset);

    CHECK (document == NULL);
    CHECK (errorOffset != SIZE_MAX);
    return 0;
}

static int test_json5_opt_in (void)
{
    const char*    text = "{\n // comment\n unquoted: 'value',\n items: [1, 2,],\n}";
    CStringView    input = c_string_view_from_cstr (text);
    CJsonDocument* document;
    CJsonValue*    root;
    CJsonValue*    value;

    document = c_json_document_new_from_data (input, C_JSON_PARSE_NONE, NULL);
    CHECK (document == NULL);
    document = c_json_document_new_from_data (input, C_JSON_PARSE_JSON5, NULL);
    CHECK (document != NULL);
    root = c_json_document_root (document);
    value = c_json_object_get (root, c_string_view_from_cstr ("unquoted"));
    CHECK (value != NULL && c_string_view_equal (c_json_value_get_string (value), c_string_view_from_cstr ("value")));
    value = c_json_object_get (root, c_string_view_from_cstr ("items"));
    CHECK (value != NULL && c_json_array_size (value) == 2);
    c_json_document_free (document);
    return 0;
}

static int test_json_mutation (void)
{
    CJsonDocument* document = c_json_document_new ();
    CJsonDocument* foreignDocument = c_json_document_new ();
    CJsonValue*    root;
    CJsonValue*    items;
    CJsonValue*    value;
    int64_t        number;
    char*          output;

    CHECK (document != NULL && foreignDocument != NULL);
    root = c_json_value_new_object (document);
    CHECK (root != NULL && c_json_document_set_root (document, root) == 0);
    root = c_json_document_root (document);
    CHECK (c_json_object_set (root, c_string_view_from_cstr ("name"),
                              c_json_value_new_string (document, c_string_view_from_cstr ("old"))) == 0);
    items = c_json_value_new_array (document);
    root = c_json_document_root (document);
    CHECK (items != NULL && c_json_object_set (root, c_string_view_from_cstr ("items"), items) == 0);
    items = c_json_object_get (c_json_document_root (document), c_string_view_from_cstr ("items"));
    CHECK (c_json_array_append (items, c_json_value_new_int64 (document, 1)) == 0);

    root = c_json_document_root (document);
    value = c_json_object_get (root, c_string_view_from_cstr ("name"));
    CHECK (c_json_value_set_string (value, c_string_view_from_cstr ("new")) == 0);
    CHECK (c_json_value_type (value) == C_JSON_TYPE_INVALID);
    root = c_json_document_root (document);
    value = c_json_object_get (root, c_string_view_from_cstr ("name"));
    CHECK (c_string_view_equal (c_json_value_get_string (value), c_string_view_from_cstr ("new")));
    root = c_json_document_root (document);
    CHECK (c_json_object_set (root, c_string_view_from_cstr ("extra"), c_json_value_new_bool (document, true)) == 0);
    root = c_json_document_root (document);
    CHECK (c_json_object_remove (root, c_string_view_from_cstr ("extra")) == 0);
    CHECK (c_json_object_get (root, c_string_view_from_cstr ("extra")) == NULL);

    root = c_json_document_root (document);
    items = c_json_object_get (root, c_string_view_from_cstr ("items"));
    CHECK (c_json_array_append (items, c_json_value_new_int64 (document, 2)) == 0);
    items = c_json_object_get (c_json_document_root (document), c_string_view_from_cstr ("items"));
    CHECK (c_json_array_set (items, 0, c_json_value_new_int64 (document, 9)) == 0);
    items = c_json_object_get (c_json_document_root (document), c_string_view_from_cstr ("items"));
    CHECK (c_json_array_remove (items, 1) == 0);
    root = c_json_document_root (document);
    items = c_json_object_get (root, c_string_view_from_cstr ("items"));
    CHECK (c_json_array_size (items) == 1);
    value = c_json_array_get (items, 0);
    CHECK (c_json_value_get_int64 (value, &number) == 0 && number == 9);
    output = c_json_value_to_data (items, C_JSON_WRITE_NONE, NULL);
    CHECK (output != NULL && strcmp (output, "[9]") == 0);
    c_free (output);

    value = c_json_value_new_null (foreignDocument);
    errno = 0;
    CHECK (c_json_object_set (root, c_string_view_from_cstr ("foreign"), value) == -1 && errno == EINVAL);
    CHECK (c_json_object_get (root, c_string_view_from_cstr ("foreign")) == NULL);
    errno = 0;
    CHECK (c_json_object_set (root, c_string_view_from_cstr ("self"), root) == -1 && errno == EINVAL);
    output = c_json_document_to_data (document, C_JSON_WRITE_NONE, NULL);
    CHECK (output != NULL && strstr (output, "\"name\":\"new\"") != NULL);
    c_free (output);
    c_json_document_free (foreignDocument);
    c_json_document_free (document);
    return 0;
}

typedef struct
{
    size_t objectCount;
    size_t arrayCount;
    size_t traverseCount;
    size_t maxDepth;
    bool   sawDuplicate;
} JsonTraversalState;

static bool test_object_visit (CStringView key, size_t index, CJsonValue* value, void* userData)
{
    JsonTraversalState* state = (JsonTraversalState*)userData;
    (void)index;
    CHECK (key.data != NULL && key.size != 0 && value != NULL);
    state->objectCount++;
    if (c_string_view_equal (key, c_string_view_from_cstr ("dup")))
        state->sawDuplicate = true;
    return false;
}

static bool test_array_visit (CStringView key, size_t index, CJsonValue* value, void* userData)
{
    JsonTraversalState* state = (JsonTraversalState*)userData;
    CHECK (key.data == NULL && value != NULL && index < 2);
    state->arrayCount++;
    return false;
}

static bool test_traverse_visit (CJsonValue* value, size_t depth, void* userData)
{
    JsonTraversalState* state = (JsonTraversalState*)userData;
    CHECK (value != NULL);
    state->traverseCount++;
    if (depth > state->maxDepth)
        state->maxDepth = depth;
    return false;
}

static int test_json_traversal (void)
{
    CJsonDocument*      document;
    CJsonValue*         root;
    CJsonValue*         empty;
    JsonTraversalState  state = { 0, 0, 0, 0, false };

    document = c_json_document_new_from_data (c_string_view_from_cstr (
        "{\"dup\":null,\"dup\":false,\"items\":[null,1],\"empty\":{}}"), C_JSON_PARSE_NONE, NULL);
    CHECK (document != NULL);
    root = c_json_document_root (document);
    CHECK (c_json_object_foreach (root, test_object_visit, &state) == 0);
    CHECK (state.objectCount == 4 && state.sawDuplicate);
    CHECK (c_json_array_foreach (c_json_object_get (root, c_string_view_from_cstr ("items")), test_array_visit, &state) == 0);
    CHECK (state.arrayCount == 2);
    empty = c_json_object_get (root, c_string_view_from_cstr ("empty"));
    CHECK (c_json_object_foreach (empty, test_object_visit, &state) == 0);
    CHECK (c_json_traverse (root, test_traverse_visit, &state) == 0);
    CHECK (state.traverseCount == 7 && state.maxDepth == 2);
    c_json_document_free (document);
    return 0;
}

int main (void)
{
    CHECK (test_standard_json () == 0);
    CHECK (test_invalid_json () == 0);
    CHECK (test_json5_opt_in () == 0);
    CHECK (test_json_mutation () == 0);
    CHECK (test_json_traversal () == 0);
    return 0;
}
