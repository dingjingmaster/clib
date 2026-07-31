#include <clib/clib.h>

#include <stdio.h>

static int string_compare (const void* left, const void* right)
{
    return c_str_compare ((const char*)left, (const char*)right);
}

static int add_score (CTree* scores, const char* name, int score)
{
    char* key = c_strdup (name);
    int*  value = (int*)c_malloc (sizeof (*value));

    if (key == NULL || value == NULL) {
        c_free (value);
        c_free (key);
        return -1;
    }
    *value = score;
    if (c_tree_insert (scores, key, value, NULL) != 0) {
        c_free (value);
        c_free (key);
        return -1;
    }
    return 0;
}

int main (void)
{
    CTree*         scores = c_tree_new (string_compare, c_free, c_free);
    CTreeIterator* iterator = NULL;
    const char*    lowerName = "L";
    void*          key;
    void*          value;
    bool           hasEntry;
    int            result = 1;

    if (scores == NULL || add_score (scores, "Ada", 98) != 0 || add_score (scores, "Linus", 95) != 0 ||
        add_score (scores, "Margaret", 99) != 0) {
        goto cleanup;
    }
    iterator = c_tree_iterator_new (scores);
    if (iterator == NULL || c_tree_iterator_lower_bound (iterator, lowerName, &key, &value, &hasEntry) != 0) {
        goto cleanup;
    }
    while (hasEntry) {
        printf ("%s: %d\n", (const char*)key, *(const int*)value);
        if (c_tree_iterator_next (iterator, &key, &value, &hasEntry) != 0) {
            goto cleanup;
        }
    }
    result = 0;

cleanup:
    c_tree_iterator_free (iterator);
    c_tree_free (scores);
    return result;
}
