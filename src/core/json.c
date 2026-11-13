#include "json.h"

#include "memory.h"

#include <3thrd/yyjson/yyjson.h>

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>

struct _CJsonValue;
struct _CJsonDocument
{
    yyjson_mut_doc*       document;
    struct _CJsonValue*   handles;
    uint64_t              generation;
};

struct _CJsonValue
{
    CJsonDocument*      document;
    yyjson_mut_val*     value;
    uint64_t             generation;
    struct _CJsonValue* next;
};

static void c_json_set_error_offset (size_t* errorOffset, size_t value)
{
    if (errorOffset != NULL)
        *errorOffset = value;
}

static void c_json_set_parse_errno (yyjson_read_code code)
{
    errno = code == YYJSON_READ_ERROR_MEMORY_ALLOCATION ? ENOMEM : EINVAL;
}

static CJsonValue* c_json_value_wrap (CJsonDocument* document, yyjson_mut_val* value)
{
    CJsonValue* handle;

    if (document == NULL || value == NULL)
        return NULL;

    for (handle = document->handles; handle != NULL; handle = handle->next) {
        if (handle->generation == document->generation && handle->value == value)
            return handle;
    }

    handle = (CJsonValue*)c_malloc (sizeof (*handle));
    if (handle == NULL)
        return NULL;
    handle->document = document;
    handle->value = value;
    handle->generation = document->generation;
    handle->next = document->handles;
    document->handles = handle;
    return handle;
}

static bool c_json_value_is_current (const CJsonValue* value)
{
    return value != NULL && value->document != NULL && value->value != NULL &&
           value->generation == value->document->generation;
}

static bool c_json_value_contains (const yyjson_mut_val* tree, const yyjson_mut_val* target)
{
    if (tree == target)
        return true;
    if (yyjson_mut_is_arr (tree)) {
        yyjson_mut_arr_iter iterator = yyjson_mut_arr_iter_with ((yyjson_mut_val*)tree);
        yyjson_mut_val*     child;

        while ((child = yyjson_mut_arr_iter_next (&iterator)) != NULL) {
            if (c_json_value_contains (child, target))
                return true;
        }
    } else if (yyjson_mut_is_obj (tree)) {
        yyjson_mut_obj_iter iterator = yyjson_mut_obj_iter_with ((yyjson_mut_val*)tree);
        yyjson_mut_val*     key;

        while ((key = yyjson_mut_obj_iter_next (&iterator)) != NULL) {
            if (c_json_value_contains (yyjson_mut_obj_iter_get_val (key), target))
                return true;
        }
    }
    return false;
}

static bool c_json_value_can_attach (CJsonValue* container, CJsonValue* value)
{
    yyjson_mut_val* root;

    if (!c_json_value_is_current (container) || !c_json_value_is_current (value) ||
        container->document != value->document)
        return false;
    if (c_json_value_contains (value->value, container->value))
        return false;
    root = yyjson_mut_doc_get_root (container->document->document);
    return root == NULL || !c_json_value_contains (root, value->value);
}

static void c_json_document_changed (CJsonDocument* document)
{
    document->generation++;
    if (document->generation == 0)
        document->generation = 1;
}

static CJsonDocument* c_json_document_new_with_root (yyjson_mut_doc* mutableDocument)
{
    CJsonDocument* document;

    if (mutableDocument == NULL)
        return NULL;
    document = (CJsonDocument*)c_malloc0 (sizeof (*document));
    if (document == NULL) {
        yyjson_mut_doc_free (mutableDocument);
        return NULL;
    }
    document->document = mutableDocument;
    document->generation = 1;
    return document;
}

static CJsonValue* c_json_value_new_with_value (CJsonDocument* document, yyjson_mut_val* value)
{
    return c_json_value_wrap (document, value);
}

CJsonDocument* c_json_document_new_from_data (CStringView data, CJsonParseFlags flags, size_t* errorOffset)
{
    yyjson_read_err*  error;
    yyjson_read_err   readError;
    yyjson_read_flag  readFlags = YYJSON_READ_NOFLAG;
    yyjson_doc*       parsed;
    yyjson_mut_doc*   mutableDocument;

    c_json_set_error_offset (errorOffset, SIZE_MAX);
    if (data.data == NULL || data.size == 0) {
        errno = EINVAL;
        c_json_set_error_offset (errorOffset, 0);
        return NULL;
    }

    if (flags != C_JSON_PARSE_NONE && flags != C_JSON_PARSE_JSON5) {
        errno = EINVAL;
        return NULL;
    }
    if ((flags & C_JSON_PARSE_JSON5) != 0)
        readFlags = YYJSON_READ_JSON5;

    error = &readError;
    parsed = yyjson_read_opts ((char*)data.data, data.size, readFlags, NULL, error);
    if (parsed == NULL) {
        c_json_set_parse_errno (error->code);
        c_json_set_error_offset (errorOffset, error->pos);
        return NULL;
    }

    mutableDocument = yyjson_doc_mut_copy (parsed, NULL);
    yyjson_doc_free (parsed);
    if (mutableDocument == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    return c_json_document_new_with_root (mutableDocument);
}

CJsonDocument* c_json_document_new (void)
{
    return c_json_document_new_with_root (yyjson_mut_doc_new (NULL));
}

void c_json_document_free (CJsonDocument* document)
{
    CJsonValue* handle;
    CJsonValue* next;

    if (document == NULL)
        return;
    for (handle = document->handles; handle != NULL; handle = next) {
        next = handle->next;
        c_free (handle);
    }
    yyjson_mut_doc_free (document->document);
    c_free (document);
}

CJsonValue* c_json_document_root (const CJsonDocument* document)
{
    if (document == NULL || document->document == NULL)
        return NULL;
    return c_json_value_wrap ((CJsonDocument*)document, yyjson_mut_doc_get_root (document->document));
}

CJsonValue* c_json_value_new_null (CJsonDocument* document)
{
    if (document == NULL || document->document == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_json_value_new_with_value (document, yyjson_mut_null (document->document));
}

CJsonValue* c_json_value_new_bool (CJsonDocument* document, bool value)
{
    if (document == NULL || document->document == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_json_value_new_with_value (document, yyjson_mut_bool (document->document, value));
}

CJsonValue* c_json_value_new_int64 (CJsonDocument* document, int64_t value)
{
    if (document == NULL || document->document == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_json_value_new_with_value (document, yyjson_mut_sint (document->document, value));
}

CJsonValue* c_json_value_new_uint64 (CJsonDocument* document, uint64_t value)
{
    if (document == NULL || document->document == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_json_value_new_with_value (document, yyjson_mut_uint (document->document, value));
}

CJsonValue* c_json_value_new_double (CJsonDocument* document, double value)
{
    if (document == NULL || document->document == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_json_value_new_with_value (document, yyjson_mut_real (document->document, value));
}

CJsonValue* c_json_value_new_string (CJsonDocument* document, CStringView value)
{
    static const char empty[] = "";

    if (document == NULL || document->document == NULL || (value.data == NULL && value.size != 0)) {
        errno = EINVAL;
        return NULL;
    }
    if (value.data == NULL)
        value.data = empty;
    return c_json_value_new_with_value (document, yyjson_mut_strncpy (document->document, value.data, value.size));
}

CJsonValue* c_json_value_new_array (CJsonDocument* document)
{
    if (document == NULL || document->document == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_json_value_new_with_value (document, yyjson_mut_arr (document->document));
}

CJsonValue* c_json_value_new_object (CJsonDocument* document)
{
    if (document == NULL || document->document == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_json_value_new_with_value (document, yyjson_mut_obj (document->document));
}

int c_json_document_set_root (CJsonDocument* document, CJsonValue* value)
{
    if (document == NULL || value == NULL || value->document != document ||
        !c_json_value_is_current (value) ||
        (yyjson_mut_doc_get_root (document->document) != NULL &&
         c_json_value_contains (yyjson_mut_doc_get_root (document->document), value->value))) {
        errno = EINVAL;
        return -1;
    }
    yyjson_mut_doc_set_root (document->document, value->value);
    c_json_document_changed (document);
    return 0;
}

char* c_json_document_to_data (const CJsonDocument* document, CJsonWriteFlags flags, size_t* size)
{
    yyjson_write_flag writeFlags = YYJSON_WRITE_NOFLAG;
    char*             result;

    if (size != NULL)
        *size = 0;
    if (document == NULL || document->document == NULL ||
        (flags != C_JSON_WRITE_NONE && flags != C_JSON_WRITE_PRETTY)) {
        errno = EINVAL;
        return NULL;
    }
    if ((flags & C_JSON_WRITE_PRETTY) != 0)
        writeFlags = YYJSON_WRITE_PRETTY;

    result = yyjson_mut_write_opts (document->document, writeFlags, NULL, size, NULL);
    if (result == NULL)
        errno = ENOMEM;
    return result;
}

char* c_json_value_to_data (const CJsonValue* value, CJsonWriteFlags flags, size_t* size)
{
    yyjson_write_flag writeFlags = YYJSON_WRITE_NOFLAG;
    char*             result;

    if (size != NULL)
        *size = 0;
    if (!c_json_value_is_current (value) || (flags != C_JSON_WRITE_NONE && flags != C_JSON_WRITE_PRETTY)) {
        errno = EINVAL;
        return NULL;
    }
    if ((flags & C_JSON_WRITE_PRETTY) != 0)
        writeFlags = YYJSON_WRITE_PRETTY;
    result = yyjson_mut_val_write_opts (value->value, writeFlags, NULL, size, NULL);
    if (result == NULL)
        errno = ENOMEM;
    return result;
}

CJsonType c_json_value_type (const CJsonValue* value)
{
    if (!c_json_value_is_current (value))
        return C_JSON_TYPE_INVALID;
    if (yyjson_mut_is_null (value->value))
        return C_JSON_TYPE_NULL;
    if (yyjson_mut_is_bool (value->value))
        return C_JSON_TYPE_BOOLEAN;
    if (yyjson_mut_is_sint (value->value))
        return C_JSON_TYPE_INT64;
    if (yyjson_mut_is_uint (value->value))
        return C_JSON_TYPE_UINT64;
    if (yyjson_mut_is_real (value->value))
        return C_JSON_TYPE_DOUBLE;
    if (yyjson_mut_is_str (value->value))
        return C_JSON_TYPE_STRING;
    if (yyjson_mut_is_arr (value->value))
        return C_JSON_TYPE_ARRAY;
    if (yyjson_mut_is_obj (value->value))
        return C_JSON_TYPE_OBJECT;
    return C_JSON_TYPE_INVALID;
}

bool c_json_value_get_bool (const CJsonValue* value)
{
    return c_json_value_is_current (value) && yyjson_mut_is_bool (value->value) && yyjson_mut_get_bool (value->value);
}

int c_json_value_get_int64 (const CJsonValue* value, int64_t* result)
{
    if (result == NULL || !c_json_value_is_current (value) || !yyjson_mut_is_int (value->value)) {
        errno = EINVAL;
        return -1;
    }
    if (yyjson_mut_is_sint (value->value)) {
        *result = yyjson_mut_get_sint (value->value);
    } else if (yyjson_mut_get_uint (value->value) <= INT64_MAX) {
        *result = (int64_t)yyjson_mut_get_uint (value->value);
    } else {
        errno = ERANGE;
        return -1;
    }
    return 0;
}

int c_json_value_get_uint64 (const CJsonValue* value, uint64_t* result)
{
    if (result == NULL || !c_json_value_is_current (value) || !yyjson_mut_is_int (value->value)) {
        errno = EINVAL;
        return -1;
    }
    if (yyjson_mut_is_uint (value->value)) {
        *result = yyjson_mut_get_uint (value->value);
    } else if (yyjson_mut_get_sint (value->value) >= 0) {
        *result = (uint64_t)yyjson_mut_get_sint (value->value);
    } else {
        errno = ERANGE;
        return -1;
    }
    return 0;
}

int c_json_value_get_double (const CJsonValue* value, double* result)
{
    if (result == NULL || !c_json_value_is_current (value) || !yyjson_mut_is_real (value->value)) {
        errno = EINVAL;
        return -1;
    }
    *result = yyjson_mut_get_real (value->value);
    return 0;
}

CStringView c_json_value_get_string (const CJsonValue* value)
{
    CStringView result = { NULL, 0 };

    if (!c_json_value_is_current (value) || !yyjson_mut_is_str (value->value))
        return result;
    result.data = yyjson_mut_get_str (value->value);
    result.size = yyjson_mut_get_len (value->value);
    return result;
}

CJsonValue* c_json_object_get (const CJsonValue* object, CStringView key)
{
    if (!c_json_value_is_current (object) || !yyjson_mut_is_obj (object->value) ||
        (key.data == NULL && key.size != 0))
        return NULL;
    return c_json_value_wrap (object->document, yyjson_mut_obj_getn (object->value, key.data, key.size));
}

CJsonValue* c_json_pointer_get (const CJsonValue* value, CStringView pointer)
{
    if (!c_json_value_is_current (value) || (pointer.data == NULL && pointer.size != 0))
        return NULL;
    return c_json_value_wrap (value->document, yyjson_mut_ptr_getn (value->value, pointer.data, pointer.size));
}

size_t c_json_array_size (const CJsonValue* array)
{
    if (!c_json_value_is_current (array) || !yyjson_mut_is_arr (array->value))
        return 0;
    return yyjson_mut_arr_size (array->value);
}

CJsonValue* c_json_array_get (const CJsonValue* array, size_t index)
{
    if (!c_json_value_is_current (array) || !yyjson_mut_is_arr (array->value))
        return NULL;
    return c_json_value_wrap (array->document, yyjson_mut_arr_get (array->value, index));
}

int c_json_value_set_null (CJsonValue* value)
{
    if (!c_json_value_is_current (value) || yyjson_mut_is_arr (value->value) || yyjson_mut_is_obj (value->value) ||
        !yyjson_mut_set_null (value->value)) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (value->document);
    return 0;
}

int c_json_value_set_bool (CJsonValue* value, bool result)
{
    if (!c_json_value_is_current (value) || yyjson_mut_is_arr (value->value) || yyjson_mut_is_obj (value->value) ||
        !yyjson_mut_set_bool (value->value, result)) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (value->document);
    return 0;
}

int c_json_value_set_int64 (CJsonValue* value, int64_t result)
{
    if (!c_json_value_is_current (value) || yyjson_mut_is_arr (value->value) || yyjson_mut_is_obj (value->value) ||
        !yyjson_mut_set_sint (value->value, result)) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (value->document);
    return 0;
}

int c_json_value_set_uint64 (CJsonValue* value, uint64_t result)
{
    if (!c_json_value_is_current (value) || yyjson_mut_is_arr (value->value) || yyjson_mut_is_obj (value->value) ||
        !yyjson_mut_set_uint (value->value, result)) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (value->document);
    return 0;
}

int c_json_value_set_double (CJsonValue* value, double result)
{
    if (!c_json_value_is_current (value) || yyjson_mut_is_arr (value->value) || yyjson_mut_is_obj (value->value) ||
        !yyjson_mut_set_real (value->value, result)) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (value->document);
    return 0;
}

int c_json_value_set_string (CJsonValue* value, CStringView result)
{
    static const char empty[] = "";
    yyjson_mut_val* copied;
    const char*     copiedString;

    if (result.data == NULL)
        result.data = empty;
    if (!c_json_value_is_current (value) || (result.size != 0 && result.data == NULL) ||
        yyjson_mut_is_arr (value->value) || yyjson_mut_is_obj (value->value)) {
        errno = EINVAL;
        return -1;
    }
    copied = yyjson_mut_strncpy (value->document->document, result.data, result.size);
    if (copied == NULL) {
        errno = ENOMEM;
        return -1;
    }
    copiedString = yyjson_mut_get_str (copied);
    if (!yyjson_mut_set_strn (value->value, copiedString, result.size)) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (value->document);
    return 0;
}

int c_json_object_set (CJsonValue* object, CStringView key, CJsonValue* value)
{
    static const char empty[] = "";
    yyjson_mut_val* keyValue;

    if (!c_json_value_is_current (object) || !yyjson_mut_is_obj (object->value) ||
        !c_json_value_can_attach (object, value) ||
        (key.data == NULL && key.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (key.data == NULL)
        key.data = empty;
    keyValue = yyjson_mut_strncpy (object->document->document, key.data, key.size);
    if (keyValue == NULL || !yyjson_mut_obj_put (object->value, keyValue, value->value)) {
        errno = ENOMEM;
        return -1;
    }
    c_json_document_changed (object->document);
    return 0;
}

int c_json_object_remove (CJsonValue* object, CStringView key)
{
    if (!c_json_value_is_current (object) || !yyjson_mut_is_obj (object->value) ||
        (key.data == NULL && key.size != 0) || yyjson_mut_obj_getn (object->value, key.data, key.size) == NULL) {
        errno = EINVAL;
        return -1;
    }
    yyjson_mut_obj_remove_keyn (object->value, key.data, key.size);
    c_json_document_changed (object->document);
    return 0;
}

int c_json_array_append (CJsonValue* array, CJsonValue* value)
{
    if (!c_json_value_is_current (array) || !yyjson_mut_is_arr (array->value) ||
        !c_json_value_can_attach (array, value) ||
        !yyjson_mut_arr_append (array->value, value->value)) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (array->document);
    return 0;
}

int c_json_array_set (CJsonValue* array, size_t index, CJsonValue* value)
{
    if (!c_json_value_is_current (array) || !yyjson_mut_is_arr (array->value) ||
        !c_json_value_can_attach (array, value) ||
        yyjson_mut_arr_replace (array->value, index, value->value) == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (array->document);
    return 0;
}

int c_json_array_remove (CJsonValue* array, size_t index)
{
    if (!c_json_value_is_current (array) || !yyjson_mut_is_arr (array->value) ||
        yyjson_mut_arr_remove (array->value, index) == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_json_document_changed (array->document);
    return 0;
}

int c_json_object_foreach (const CJsonValue* object, CJsonForeachFunc visit, void* userData)
{
    yyjson_mut_obj_iter iterator;
    yyjson_mut_val*     key;
    size_t              index = 0;

    if (!c_json_value_is_current (object) || !yyjson_mut_is_obj (object->value) || visit == NULL) {
        errno = EINVAL;
        return -1;
    }
    iterator = yyjson_mut_obj_iter_with (object->value);
    while ((key = yyjson_mut_obj_iter_next (&iterator)) != NULL) {
        CJsonValue* value = c_json_value_wrap ((CJsonDocument*)object->document, yyjson_mut_obj_iter_get_val (key));
        CStringView keyView = { yyjson_mut_get_str (key), yyjson_mut_get_len (key) };

        if (value == NULL) {
            errno = ENOMEM;
            return -1;
        }
        if (visit (keyView, index++, value, userData))
            break;
    }
    return 0;
}

int c_json_array_foreach (const CJsonValue* array, CJsonForeachFunc visit, void* userData)
{
    yyjson_mut_arr_iter iterator;
    yyjson_mut_val*     value;
    CStringView         emptyKey = { NULL, 0 };
    size_t              index = 0;

    if (!c_json_value_is_current (array) || !yyjson_mut_is_arr (array->value) || visit == NULL) {
        errno = EINVAL;
        return -1;
    }
    iterator = yyjson_mut_arr_iter_with (array->value);
    while ((value = yyjson_mut_arr_iter_next (&iterator)) != NULL) {
        CJsonValue* wrapped = c_json_value_wrap ((CJsonDocument*)array->document, value);

        if (wrapped == NULL) {
            errno = ENOMEM;
            return -1;
        }
        if (visit (emptyKey, index++, wrapped, userData))
            break;
    }
    return 0;
}

static int c_json_traverse_value (CJsonValue* value, size_t depth, CJsonTraverseFunc visit, void* userData)
{
    if (visit (value, depth, userData))
        return 1;
    if (yyjson_mut_is_arr (value->value)) {
        yyjson_mut_arr_iter iterator = yyjson_mut_arr_iter_with (value->value);
        yyjson_mut_val*     child;

        while ((child = yyjson_mut_arr_iter_next (&iterator)) != NULL) {
            CJsonValue* wrapped = c_json_value_wrap (value->document, child);
            int         result;

            if (wrapped == NULL) {
                errno = ENOMEM;
                return -1;
            }
            result = c_json_traverse_value (wrapped, depth + 1, visit, userData);
            if (result != 0)
                return result;
        }
    } else if (yyjson_mut_is_obj (value->value)) {
        yyjson_mut_obj_iter iterator = yyjson_mut_obj_iter_with (value->value);
        yyjson_mut_val*     key;

        while ((key = yyjson_mut_obj_iter_next (&iterator)) != NULL) {
            CJsonValue* wrapped = c_json_value_wrap (value->document, yyjson_mut_obj_iter_get_val (key));
            int         result;

            if (wrapped == NULL) {
                errno = ENOMEM;
                return -1;
            }
            result = c_json_traverse_value (wrapped, depth + 1, visit, userData);
            if (result != 0)
                return result;
        }
    }
    return 0;
}

int c_json_traverse (CJsonValue* root, CJsonTraverseFunc visit, void* userData)
{
    int result;

    if (!c_json_value_is_current (root) || visit == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_json_traverse_value (root, 0, visit, userData);
    return result < 0 ? -1 : 0;
}
