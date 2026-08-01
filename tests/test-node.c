#include <clib/node.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf (stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition);                           \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

static int test_basic_tree (void)
{
    CNode* root = c_node_new ((void*)"root", NULL);
    CNode* first = c_node_new ((void*)"first", NULL);
    CNode* second = c_node_new ((void*)"second", NULL);
    void*  data = NULL;

    CHECK (root != NULL && first != NULL && second != NULL);
    CHECK (c_node_append (root, first) == 0);
    CHECK (c_node_prepend (root, second) == 0);
    CHECK (c_node_n_children (root) == 2);
    CHECK (c_node_first_child (root) == second);
    CHECK (c_node_next (second) == first);
    CHECK (c_node_previous (first) == second);
    CHECK (c_node_child_position (first) == 1);
    CHECK (c_node_parent (first) == root);
    CHECK (c_node_root (first) == root);
    CHECK (c_node_is_ancestor (root, first));
    CHECK (c_node_data (first, &data) && data == (void*)"first");
    CHECK (c_node_unlink (second) == 0);
    CHECK (c_node_parent (second) == NULL);
    CHECK (c_node_n_children (root) == 1);
    c_node_free (second);
    c_node_free (root);
    return 0;
}

static int test_invalid_insertions (void)
{
    CNode* root = c_node_new (NULL, NULL);
    CNode* child = c_node_new (NULL, NULL);

    CHECK (root != NULL && child != NULL);
    errno = 0;
    CHECK (c_node_insert (root, 1, child) == -1 && errno == EINVAL);
    CHECK (c_node_append (root, child) == 0);
    errno = 0;
    CHECK (c_node_append (child, root) == -1 && errno == EINVAL);
    c_node_free (root);
    return 0;
}

int main (void)
{
    CHECK (test_basic_tree () == 0);
    CHECK (test_invalid_insertions () == 0);
    return 0;
}
