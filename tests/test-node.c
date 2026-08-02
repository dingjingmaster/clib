#include <clib/node.h>

#include <errno.h>
#include <stdint.h>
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

static bool count_visit (CNode* node, void* userData)
{
    size_t* count = (size_t*)userData;

    (void)node;
    ++*count;
    return false;
}

static size_t gsDestroyedCount;

static void count_destroy (void* data)
{
    ++gsDestroyedCount;
    free (data);
}

static int copy_int (const void* source, void** result, void* userData)
{
    int* copy;

    (void)userData;
    if (source == NULL) {
        *result = NULL;
        return 0;
    }
    copy = (int*)malloc (sizeof (*copy));
    if (copy == NULL)
        return -1;
    *copy = *(const int*)source;
    *result = copy;
    return 0;
}

static int test_queries_copy_and_traverse (void)
{
    CNode* root = c_node_new (NULL, NULL);
    CNode* child = c_node_new (NULL, NULL);
    CNode* leaf = c_node_new (NULL, NULL);
    CNode* copy;
    CNode* deepCopy;
    int*   rootValue = (int*)malloc (sizeof (*rootValue));
    int*   childValue = (int*)malloc (sizeof (*childValue));
    void*  data = NULL;
    size_t count = 0;

    CHECK (root != NULL && child != NULL && leaf != NULL && rootValue != NULL && childValue != NULL);
    *rootValue = 7;
    *childValue = 8;
    CHECK (c_node_set_data (root, rootValue, count_destroy) == 0);
    CHECK (c_node_set_data (child, childValue, count_destroy) == 0);
    CHECK (c_node_append (root, child) == 0);
    CHECK (c_node_append (child, leaf) == 0);
    CHECK (c_node_depth (leaf) == 2);
    CHECK (c_node_max_depth (root) == 2);
    CHECK (c_node_n_nodes (root, C_NODE_TRAVERSE_ALL) == 3);
    CHECK (c_node_n_nodes (root, C_NODE_TRAVERSE_LEAVES) == 1);
    CHECK (c_node_traverse (root, C_NODE_TRAVERSE_PRE_ORDER, C_NODE_TRAVERSE_ALL, SIZE_MAX, count_visit, &count) == 0);
    CHECK (count == 3);
    count = 0;
    CHECK (c_node_traverse (root, C_NODE_TRAVERSE_POST_ORDER, C_NODE_TRAVERSE_ALL, SIZE_MAX, count_visit, &count) ==
               0 &&
           count == 3);
    count = 0;
    CHECK (c_node_traverse (root, C_NODE_TRAVERSE_IN_ORDER, C_NODE_TRAVERSE_ALL, SIZE_MAX, count_visit, &count) == 0 &&
           count == 3);
    count = 0;
    CHECK (c_node_traverse (root, C_NODE_TRAVERSE_LEVEL_ORDER, C_NODE_TRAVERSE_ALL, 1, count_visit, &count) == 0);
    CHECK (count == 2);
    copy = c_node_copy (root);
    CHECK (copy != NULL && c_node_n_nodes (copy, C_NODE_TRAVERSE_ALL) == 3);
    CHECK (c_node_data (copy, &data) && data == rootValue);
    gsDestroyedCount = 0;
    deepCopy = c_node_copy_deep (root, copy_int, NULL);
    CHECK (deepCopy != NULL && c_node_data (deepCopy, &data) && data != rootValue && *(int*)data == 7);
    c_node_free (deepCopy);
    CHECK (gsDestroyedCount == 2);
    c_node_free (copy);
    c_node_free (root);
    CHECK (gsDestroyedCount == 4);
    return 0;
}

int main (void)
{
    CHECK (test_basic_tree () == 0);
    CHECK (test_invalid_insertions () == 0);
    CHECK (test_queries_copy_and_traverse () == 0);
    return 0;
}
