#include <clib/sequence-iterator.h>
#include <errno.h>
#include <stdlib.h>
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x))                                                                                                      \
            return __LINE__;                                                                                           \
    } while (0)
static int* new_int (int v)
{
    int* p = malloc (sizeof (*p));
    if (p)
        *p = v;
    return p;
}
int main (void)
{
    CSequence*         s = c_sequence_new (free);
    CSequenceIterator* it;
    void*              value = NULL;
    void*              stolen = NULL;
    bool               has = false;
    size_t             pos;
    CHECK (s != NULL);
    CHECK (c_sequence_append (s, new_int (1)) == 0);
    CHECK (c_sequence_append (s, new_int (3)) == 0);
    it = c_sequence_iterator_new (s);
    CHECK (it != NULL);
    CHECK (c_sequence_iterator_next (it, &value, &has) == 0 && has && *(int*)value == 1);
    CHECK (c_sequence_iterator_position (it, &pos) == 0 && pos == 0);
    CHECK (c_sequence_iterator_insert_after (it, new_int (2)) == 0);
    CHECK (c_sequence_iterator_next (it, &value, &has) == 0 && has && *(int*)value == 2);
    CHECK (c_sequence_iterator_replace (it, new_int (20)) == 0);
    CHECK (c_sequence_iterator_remove (it) == 0);
    CHECK (c_sequence_iterator_next (it, &value, &has) == 0 && has && *(int*)value == 3);
    CHECK (c_sequence_iterator_steal (it, &stolen) == 0 && *(int*)stolen == 3);
    free (stolen);
    CHECK (c_sequence_iterator_previous (it, &value, &has) == 0 && has && *(int*)value == 1);
    CHECK (c_sequence_append (s, new_int (4)) == 0);
    errno = 0;
    CHECK (c_sequence_iterator_get (it, &value) == -1 && errno == EINVAL);
    c_sequence_iterator_free (it);
    c_sequence_free (s);
    return 0;
}
