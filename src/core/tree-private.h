#ifndef CLIB_TREE_PRIVATE_H
#define CLIB_TREE_PRIVATE_H

#include "tree.h"

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CTreeNode CTreeNode;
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
    CCompareFunc   compare;
    CDestroyNotify keyDestroy;
    CDestroyNotify valueDestroy;
};

#endif
