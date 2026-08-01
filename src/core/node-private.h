#ifndef CLIB_NODE_PRIVATE_H
#define CLIB_NODE_PRIVATE_H

#include "node.h"

struct _CNode
{
    void*          data;
    CDestroyNotify destroy;
    CNode*         parent;
    CNode*         previous;
    CNode*         next;
    CNode*         firstChild;
    CNode*         lastChild;
};

#endif
