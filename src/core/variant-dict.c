#include "variant-dict.h"

#include "memory.h"
#include "variant-iterator.h"

#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

struct _CVariantDict
{
    char**     keys;
    CVariant** values;
    size_t     size;
    size_t     capacity;
};

static bool c_variant_dict_key_valid (CStringView key)
{
    return key.data != NULL && key.size != 0 && memchr (key.data, '\0', key.size) == NULL;
}

static size_t c_variant_dict_find (const CVariantDict* dict, CStringView key)
{
    size_t index;
    for (index = 0; index < dict->size; ++index) {
        if (strlen (dict->keys[index]) == key.size && memcmp (dict->keys[index], key.data, key.size) == 0)
            return index;
    }
    return SIZE_MAX;
}

static int c_variant_dict_reserve (CVariantDict* dict, size_t capacity)
{
    char**     keys;
    CVariant** values;
    if (capacity <= dict->capacity)
        return 0;
    keys = (char**)c_realloc_array (dict->keys, capacity, sizeof (*keys));
    if (keys == NULL)
        return -1;
    values = (CVariant**)c_realloc_array (dict->values, capacity, sizeof (*values));
    if (values == NULL) {
        dict->keys = keys;
        return -1;
    }
    dict->keys = keys;
    dict->values = values;
    dict->capacity = capacity;
    return 0;
}

static int c_variant_dict_insert_owned (CVariantDict* dict, char* key, CVariant* value)
{
    size_t index = c_variant_dict_find (dict, (CStringView){key, strlen (key)});
    if (index != SIZE_MAX) {
        c_free (dict->keys[index]);
        c_variant_unref (dict->values[index]);
        dict->keys[index] = key;
        dict->values[index] = value;
        return 0;
    }
    if (dict->size == dict->capacity) {
        size_t capacity = dict->capacity == 0 ? 4 : dict->capacity * 2;
        if (capacity < dict->capacity || c_variant_dict_reserve (dict, capacity) != 0)
            return -1;
    }
    dict->keys[dict->size] = key;
    dict->values[dict->size] = value;
    ++dict->size;
    return 0;
}

CVariantDict* c_variant_dict_new (const CVariant* fromDictionary)
{
    CVariantDict*     dict;
    CVariantIterator* iterator;
    CVariant*         entry = NULL;
    bool              hasChild;

    dict = (CVariantDict*)c_calloc (1, sizeof (*dict));
    if (dict == NULL)
        return NULL;
    if (fromDictionary == NULL)
        return dict;
    if (c_variant_type (fromDictionary) != C_VARIANT_TYPE_DICTIONARY) {
        errno = EINVAL;
        c_variant_dict_free (dict);
        return NULL;
    }
    iterator = c_variant_iterator_new (fromDictionary);
    if (iterator == NULL) {
        c_variant_dict_free (dict);
        return NULL;
    }
    while (true) {
        CVariant*   key = NULL;
        CVariant*   value = NULL;
        CStringView keyText;
        char*       copiedKey;
        int         iteratorResult = c_variant_iterator_next (iterator, &entry, &hasChild);
        if (iteratorResult != 0) {
            c_variant_iterator_free (iterator);
            c_variant_dict_free (dict);
            return NULL;
        }
        if (!hasChild)
            break;
        if (c_variant_get_dict_entry (entry, &key, &value) != 0 || c_variant_get_string (key, &keyText) != 0 ||
            !c_variant_dict_key_valid (keyText)) {
            c_variant_unref (entry);
            c_variant_iterator_free (iterator);
            c_variant_dict_free (dict);
            errno = EINVAL;
            return NULL;
        }
        copiedKey = (char*)c_malloc (keyText.size + 1);
        if (copiedKey == NULL) {
            c_variant_unref (value);
            c_variant_unref (key);
            c_variant_unref (entry);
            c_variant_iterator_free (iterator);
            c_variant_dict_free (dict);
            return NULL;
        }
        memcpy (copiedKey, keyText.data, keyText.size);
        copiedKey[keyText.size] = '\0';
        if (c_variant_type (value) == C_VARIANT_TYPE_VARIANT) {
            CVariant* unwrapped;
            if (c_variant_get_variant (value, &unwrapped) != 0) {
                c_free (copiedKey);
                c_variant_unref (value);
                c_variant_unref (key);
                c_variant_unref (entry);
                c_variant_iterator_free (iterator);
                c_variant_dict_free (dict);
                return NULL;
            }
            c_variant_unref (value);
            value = unwrapped;
        }
        if (c_variant_dict_insert_owned (dict, copiedKey, value) != 0) {
            c_free (copiedKey);
            c_variant_unref (value);
            c_variant_unref (key);
            c_variant_unref (entry);
            c_variant_iterator_free (iterator);
            c_variant_dict_free (dict);
            return NULL;
        }
        c_variant_unref (key);
        c_variant_unref (entry);
    }
    c_variant_iterator_free (iterator);
    return dict;
}

void c_variant_dict_clear (CVariantDict* dict)
{
    size_t index;
    if (dict == NULL)
        return;
    for (index = 0; index < dict->size; ++index) {
        c_free (dict->keys[index]);
        c_variant_unref (dict->values[index]);
    }
    dict->size = 0;
}

void c_variant_dict_free (CVariantDict* dict)
{
    if (dict == NULL)
        return;
    c_variant_dict_clear (dict);
    c_free (dict->keys);
    c_free (dict->values);
    c_free (dict);
}

bool c_variant_dict_contains (const CVariantDict* dict, CStringView key)
{
    return dict != NULL && c_variant_dict_key_valid (key) && c_variant_dict_find (dict, key) != SIZE_MAX;
}

int c_variant_dict_insert (CVariantDict* dict, CStringView key, CVariant* value)
{
    char*     copiedKey;
    CVariant* reference;
    if (dict == NULL || !c_variant_dict_key_valid (key) || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    copiedKey = (char*)c_malloc (key.size + 1);
    if (copiedKey == NULL)
        return -1;
    memcpy (copiedKey, key.data, key.size);
    copiedKey[key.size] = '\0';
    reference = c_variant_ref (value);
    if (reference == NULL) {
        c_free (copiedKey);
        return -1;
    }
    if (c_variant_dict_insert_owned (dict, copiedKey, reference) != 0) {
        c_free (copiedKey);
        c_variant_unref (reference);
        return -1;
    }
    return 0;
}

int c_variant_dict_insert_value (CVariantDict* dict, CStringView key, CVariant* value)
{
    return c_variant_dict_insert (dict, key, value);
}

int c_variant_dict_insert_va (CVariantDict* dict, CStringView key, const char* format, va_list* arguments)
{
    CVariant* value;
    int       result;

    if (dict == NULL || !c_variant_dict_key_valid (key) || format == NULL || arguments == NULL) {
        errno = EINVAL;
        return -1;
    }
    value = c_variant_new_va (format, arguments);
    if (value == NULL)
        return -1;
    result = c_variant_dict_insert (dict, key, value);
    c_variant_unref (value);
    return result;
}

int c_variant_dict_insert_format (CVariantDict* dict, CStringView key, const char* format, ...)
{
    va_list arguments;
    int     result;

    va_start (arguments, format);
    result = c_variant_dict_insert_va (dict, key, format, &arguments);
    va_end (arguments);
    return result;
}

int c_variant_dict_lookup (const CVariantDict* dict, CStringView key, CVariant** value)
{
    size_t index;
    if (dict == NULL || !c_variant_dict_key_valid (key) || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    index = c_variant_dict_find (dict, key);
    if (index == SIZE_MAX) {
        errno = ENOENT;
        return -1;
    }
    *value = c_variant_ref (dict->values[index]);
    return *value == NULL ? -1 : 0;
}

int c_variant_dict_lookup_va (const CVariantDict* dict, CStringView key, const char* format, va_list* arguments)
{
    CVariant* value = NULL;
    int       result;

    if (format == NULL || arguments == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_variant_dict_lookup (dict, key, &value) != 0)
        return -1;
    result = c_variant_get_va (value, format, arguments);
    c_variant_unref (value);
    return result;
}

int c_variant_dict_lookup_format (const CVariantDict* dict, CStringView key, const char* format, ...)
{
    va_list arguments;
    int     result;

    va_start (arguments, format);
    result = c_variant_dict_lookup_va (dict, key, format, &arguments);
    va_end (arguments);
    return result;
}

bool c_variant_dict_remove (CVariantDict* dict, CStringView key)
{
    size_t index;
    if (dict == NULL || !c_variant_dict_key_valid (key))
        return false;
    index = c_variant_dict_find (dict, key);
    if (index == SIZE_MAX)
        return false;
    c_free (dict->keys[index]);
    c_variant_unref (dict->values[index]);
    if (index + 1 < dict->size) {
        memmove (dict->keys + index, dict->keys + index + 1, (dict->size - index - 1) * sizeof (*dict->keys));
        memmove (dict->values + index, dict->values + index + 1, (dict->size - index - 1) * sizeof (*dict->values));
    }
    --dict->size;
    return true;
}

CVariant* c_variant_dict_end (CVariantDict* dict)
{
    CVariant** entries;
    CVariant*  result;
    bool       wrapValues = false;
    size_t     index;
    if (dict == NULL || dict->size == 0) {
        errno = EINVAL;
        return NULL;
    }
    for (index = 1; index < dict->size; ++index) {
        if (c_variant_type (dict->values[index]) != c_variant_type (dict->values[0])) {
            wrapValues = true;
            break;
        }
    }
    entries = (CVariant**)c_calloc_array (dict->size, sizeof (*entries));
    if (entries == NULL)
        return NULL;
    for (index = 0; index < dict->size; ++index) {
        CVariant* key = c_variant_new_string ((CStringView){dict->keys[index], strlen (dict->keys[index])});
        CVariant* value =
            wrapValues ? c_variant_new_variant (dict->values[index]) : c_variant_ref (dict->values[index]);
        if (key == NULL || value == NULL || (entries[index] = c_variant_new_dict_entry (key, value)) == NULL) {
            c_variant_unref (value);
            c_variant_unref (key);
            while (index != 0)
                c_variant_unref (entries[--index]);
            c_free (entries);
            return NULL;
        }
        c_variant_unref (value);
        c_variant_unref (key);
    }
    result = c_variant_new_dictionary (entries, dict->size);
    for (index = 0; index < dict->size; ++index)
        c_variant_unref (entries[index]);
    c_free (entries);
    if (result != NULL)
        c_variant_dict_clear (dict);
    return result;
}
