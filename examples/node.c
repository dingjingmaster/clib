#include <clib/node.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int* new_int (int value)
{
    int* result = (int*)malloc (sizeof (*result));

    if (result != NULL)
        *result = value;
    return result;
}

static bool print_node (CNode* node, void* userData)
{
    void* data = NULL;

    (void)userData;
    if (!c_node_data (node, &data))
        return true;
    printf ("%d ", *(int*)data);
    return false;
}

int main (void)
{
    CNode* root = c_node_new (new_int (1), free);
    CNode* left = c_node_new (new_int (2), free);
    CNode* right = c_node_new (new_int (3), free);

    if (root == NULL || left == NULL || right == NULL) {
        c_node_free (root);
        c_node_free (left);
        c_node_free (right);
        return 1;
    }
    if (c_node_append (root, left) != 0) {
        c_node_free (root);
        c_node_free (right);
        return 1;
    }
    if (c_node_append (root, right) != 0) {
        c_node_free (root);
        c_node_free (right);
        return 1;
    }
    if (c_node_traverse (root, C_NODE_TRAVERSE_PRE_ORDER, C_NODE_TRAVERSE_ALL, SIZE_MAX, print_node, NULL) != 0) {
        c_node_free (root);
        return 1;
    }
    puts ("");
    c_node_free (root);
    return 0;
}
