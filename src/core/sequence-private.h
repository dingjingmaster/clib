#ifndef CLIB_SEQUENCE_PRIVATE_H
#define CLIB_SEQUENCE_PRIVATE_H

#include "sequence.h"

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CSequenceNode CSequenceNode;
/* NOLINTEND(bugprone-reserved-identifier) */

struct _CSequenceNode
{
    void*          value;
    CSequenceNode* parent;
    CSequenceNode* left;
    CSequenceNode* right;
    size_t         height;
    size_t         subtreeSize;
};

struct _CSequence
{
    CSequenceNode* root;
    size_t         size;
    size_t         version;
    CDestroyNotify destroy;
};

CSequenceNode* c_sequence_node_at_internal (const CSequence* sequence, size_t index);
CSequenceNode* c_sequence_node_first_internal (const CSequence* sequence);
CSequenceNode* c_sequence_node_last_internal (const CSequence* sequence);
CSequenceNode* c_sequence_node_next_internal (const CSequenceNode* node);
CSequenceNode* c_sequence_node_previous_internal (const CSequenceNode* node);
size_t         c_sequence_node_position_internal (const CSequenceNode* node);
int            c_sequence_insert_internal (CSequence* sequence, size_t index, void* value, CSequenceNode** inserted);
void           c_sequence_remove_node_internal (CSequence* sequence, CSequenceNode* node, bool destroy, void** value);
int            c_sequence_move_node_internal (CSequence* destination, size_t destinationIndex, CSequence* source,
                                              CSequenceNode* node, CSequenceNode** moved);

#endif
