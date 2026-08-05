#ifndef CLIB_TREE_PRIVATE_H
#define CLIB_TREE_PRIVATE_H

#include "tree.h"

#include <stdint.h>

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
/* NOLINTEND(bugprone-reserved-identifier) */

struct _CTreeNode
{
    void*      key;
    void*      value;
    CTreeNode* parent;
    CTreeNode* left;
    CTreeNode* right;
    size_t     height;
};

struct _CTree
{
    CTreeNode*     root;
    size_t         size;
    size_t         version;
    uint32_t       references;
    CCompareFunc   compare;
    CDestroyNotify keyDestroy;
    CDestroyNotify valueDestroy;
};

CTreeNode* c_tree_node_first_internal (const CTree* tree);
CTreeNode* c_tree_node_last_internal (const CTree* tree);
CTreeNode* c_tree_node_next_internal (const CTreeNode* node);
CTreeNode* c_tree_node_previous_internal (const CTreeNode* node);
CTreeNode* c_tree_node_find_internal (const CTree* tree, const void* key);
CTreeNode* c_tree_node_lower_bound_internal (const CTree* tree, const void* key);
CTreeNode* c_tree_node_upper_bound_internal (const CTree* tree, const void* key);
void       c_tree_remove_node_internal (CTree* tree, CTreeNode* node, bool destroy, void** key, void** value);

#endif
