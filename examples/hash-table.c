#include <clib/clib.h>

#include <stdio.h>

static int add_score (CHashTable* scores, const char* name, int score)
{
    char* key = c_strdup (name);
    int*  value = (int*)c_malloc (sizeof (*value));

    if (key == NULL || value == NULL) {
        c_free (value);
        c_free (key);
        return -1;
    }
    *value = score;
    if (c_hash_table_insert (scores, key, value, NULL) != 0) {
        c_free (value);
        c_free (key);
        return -1;
    }
    return 0;
}

int main (void)
{
    CHashTable*    scores = c_hash_table_new (c_str_hash, c_str_equal, c_free, c_free);
    CHashIterator* iterator = NULL;
    void*          key;
    void*          value;
    bool           hasEntry;
    int            result = 1;

    if (scores == NULL || add_score (scores, "Ada", 98) != 0 || add_score (scores, "Linus", 95) != 0) {
        goto cleanup;
    }
    iterator = c_hash_iterator_new (scores);
    if (iterator == NULL) {
        goto cleanup;
    }
    for (;;) {
        if (c_hash_iterator_next (iterator, &key, &value, &hasEntry) != 0) {
            goto cleanup;
        }
        if (!hasEntry) {
            break;
        }
        printf ("%s: %d\n", (const char*)key, *(const int*)value);
    }
    result = 0;

cleanup:
    c_hash_iterator_free (iterator);
    c_hash_table_free (scores);
    return result;
}
