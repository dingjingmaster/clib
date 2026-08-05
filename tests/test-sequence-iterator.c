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
    int                order = 0;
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

    s = c_sequence_new (free);
    CHECK (s != NULL);
    CHECK (c_sequence_append (s, new_int (10)) == 0);
    CHECK (c_sequence_append (s, new_int (20)) == 0);
    CHECK (c_sequence_append (s, new_int (30)) == 0);
    it = c_sequence_iterator_new (s);
    CHECK (it != NULL);
    CSequenceIterator* target = c_sequence_iterator_new (s);
    CHECK (target != NULL);
    CHECK (c_sequence_iterator_at (it, 0, &value, &has) == 0 && has && *(int*)value == 10);
    CHECK (c_sequence_iterator_at (target, 2, &value, &has) == 0 && has && *(int*)value == 30);
    CHECK (c_sequence_iterator_compare (it, target, &order) == 0 && order < 0);
    CHECK (c_sequence_iterator_move_to (target, it) == 0);
    CHECK (c_sequence_iterator_first (it, &value, &has) == 0 && has && *(int*)value == 30);
    CHECK (c_sequence_iterator_next (it, &value, &has) == 0 && has && *(int*)value == 10);
    CHECK (c_sequence_iterator_next (it, &value, &has) == 0 && has && *(int*)value == 20);
    CHECK (c_sequence_iterator_compare (target, it, &order) == 0 && order < 0);
    CHECK (c_sequence_iterator_swap (target, it) == 0);
    CHECK (c_sequence_iterator_first (it, &value, &has) == 0 && has && *(int*)value == 20);
    CHECK (c_sequence_iterator_next (it, &value, &has) == 0 && has && *(int*)value == 10);
    CHECK (c_sequence_iterator_next (it, &value, &has) == 0 && has && *(int*)value == 30);
    c_sequence_iterator_free (target);
    c_sequence_iterator_free (it);
    c_sequence_free (s);

    s = c_sequence_new (free);
    CSequence* other = c_sequence_new (free);
    CHECK (s != NULL && other != NULL);
    CHECK (c_sequence_append (s, new_int (1)) == 0);
    CHECK (c_sequence_append (other, new_int (2)) == 0);
    it = c_sequence_iterator_new (s);
    target = c_sequence_iterator_new (other);
    CHECK (it != NULL && target != NULL);
    CHECK (c_sequence_iterator_first (it, &value, &has) == 0 && has && *(int*)value == 1);
    CHECK (c_sequence_iterator_first (target, &value, &has) == 0 && has && *(int*)value == 2);
    CHECK (c_sequence_iterator_move_to (it, target) == 0);
    CHECK (c_sequence_size (s) == 0);
    CHECK (c_sequence_size (other) == 2);
    CHECK (c_sequence_iterator_sequence (it) == other);
    CHECK (c_sequence_iterator_get (it, &value) == 0 && *(int*)value == 1);
    CHECK (c_sequence_iterator_compare (it, target, &order) == 0 && order < 0);
    c_sequence_iterator_free (target);
    c_sequence_iterator_free (it);
    c_sequence_free (other);
    c_sequence_free (s);
    return 0;
}
