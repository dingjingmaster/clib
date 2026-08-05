#include "sequence-iterator.h"

#include "sequence-private.h"

#include <clib/memory.h>

#include <errno.h>

typedef enum
{
    C_SEQUENCE_ITERATOR_UNPOSITIONED,
    C_SEQUENCE_ITERATOR_CURRENT,
    C_SEQUENCE_ITERATOR_BEFORE,
    C_SEQUENCE_ITERATOR_AFTER,
    C_SEQUENCE_ITERATOR_REMOVED
} CSequenceIteratorState;

struct _CSequenceIterator
{
    CSequence*             sequence;
    CSequenceNode*         current;
    CSequenceNode*         previous;
    CSequenceNode*         next;
    size_t                 expectedVersion;
    CSequenceIteratorState state;
};

static int c_sequence_iterator_validate (const CSequenceIterator* iterator)
{
    if (iterator == NULL || iterator->sequence == NULL || iterator->expectedVersion != iterator->sequence->version) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

static int c_sequence_iterator_set (CSequenceIterator* iterator, CSequenceNode* node, CSequenceIteratorState emptyState,
                                    void** value, bool* hasEntry)
{
    if (c_sequence_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    iterator->current = node;
    iterator->previous = NULL;
    iterator->next = NULL;
    iterator->state = node == NULL ? emptyState : C_SEQUENCE_ITERATOR_CURRENT;
    *hasEntry = node != NULL;
    if (node != NULL && value != NULL) {
        *value = node->value;
    }
    return 0;
}

static int c_sequence_iterator_require_current (const CSequenceIterator* iterator)
{
    if (c_sequence_iterator_validate (iterator) != 0) {
        return -1;
    }
    if (iterator->state != C_SEQUENCE_ITERATOR_CURRENT || iterator->current == NULL) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

CSequenceIterator* c_sequence_iterator_new (CSequence* sequence)
{
    CSequenceIterator* iterator;

    if (sequence == NULL) {
        errno = EINVAL;
        return NULL;
    }
    iterator = c_calloc (1, sizeof (*iterator));
    if (iterator != NULL) {
        iterator->sequence = sequence;
        iterator->expectedVersion = sequence->version;
        iterator->state = C_SEQUENCE_ITERATOR_UNPOSITIONED;
    }
    return iterator;
}

void c_sequence_iterator_free (CSequenceIterator* iterator)
{
    c_free (iterator);
}

int c_sequence_iterator_first (CSequenceIterator* iterator, void** value, bool* hasEntry)
{
    CSequenceNode* node;
    if (c_sequence_iterator_validate (iterator) != 0)
        return -1;
    node = c_sequence_node_first_internal (iterator->sequence);
    return c_sequence_iterator_set (iterator, node, C_SEQUENCE_ITERATOR_AFTER, value, hasEntry);
}

int c_sequence_iterator_last (CSequenceIterator* iterator, void** value, bool* hasEntry)
{
    CSequenceNode* node;
    if (c_sequence_iterator_validate (iterator) != 0)
        return -1;
    node = c_sequence_node_last_internal (iterator->sequence);
    return c_sequence_iterator_set (iterator, node, C_SEQUENCE_ITERATOR_BEFORE, value, hasEntry);
}

int c_sequence_iterator_at (CSequenceIterator* iterator, size_t index, void** value, bool* hasEntry)
{
    CSequenceNode* node;
    if (c_sequence_iterator_validate (iterator) != 0)
        return -1;
    node = c_sequence_node_at_internal (iterator->sequence, index);
    return c_sequence_iterator_set (iterator, node, C_SEQUENCE_ITERATOR_AFTER, value, hasEntry);
}

int c_sequence_iterator_next (CSequenceIterator* iterator, void** value, bool* hasEntry)
{
    CSequenceNode* node = NULL;
    if (c_sequence_iterator_validate (iterator) != 0)
        return -1;
    if (iterator->state == C_SEQUENCE_ITERATOR_UNPOSITIONED)
        node = c_sequence_node_first_internal (iterator->sequence);
    else if (iterator->state == C_SEQUENCE_ITERATOR_CURRENT)
        node = c_sequence_node_next_internal (iterator->current);
    else if (iterator->state == C_SEQUENCE_ITERATOR_REMOVED)
        node = iterator->next;
    return c_sequence_iterator_set (iterator, node, C_SEQUENCE_ITERATOR_AFTER, value, hasEntry);
}

int c_sequence_iterator_previous (CSequenceIterator* iterator, void** value, bool* hasEntry)
{
    CSequenceNode* node = NULL;
    if (c_sequence_iterator_validate (iterator) != 0)
        return -1;
    if (iterator->state == C_SEQUENCE_ITERATOR_UNPOSITIONED)
        node = c_sequence_node_last_internal (iterator->sequence);
    else if (iterator->state == C_SEQUENCE_ITERATOR_CURRENT)
        node = c_sequence_node_previous_internal (iterator->current);
    else if (iterator->state == C_SEQUENCE_ITERATOR_REMOVED)
        node = iterator->previous;
    return c_sequence_iterator_set (iterator, node, C_SEQUENCE_ITERATOR_BEFORE, value, hasEntry);
}

int c_sequence_iterator_get (CSequenceIterator* iterator, void** value)
{
    if (c_sequence_iterator_require_current (iterator) != 0)
        return -1;
    if (value != NULL)
        *value = iterator->current->value;
    return 0;
}

// cppcheck-suppress constParameterPointer
int c_sequence_iterator_position (CSequenceIterator* iterator, size_t* position)
{
    if (c_sequence_iterator_require_current (iterator) != 0 || position == NULL) {
        errno = EINVAL;
        return -1;
    }
    *position = c_sequence_node_position_internal (iterator->current);
    return 0;
}

static int c_sequence_iterator_insert (CSequenceIterator* iterator, void* value, bool after)
{
    size_t index;
    if (c_sequence_iterator_require_current (iterator) != 0)
        return -1;
    index = c_sequence_node_position_internal (iterator->current) + (after ? 1u : 0u);
    if (c_sequence_insert_internal (iterator->sequence, index, value, NULL) != 0)
        return -1;
    iterator->expectedVersion = iterator->sequence->version;
    return 0;
}

int c_sequence_iterator_insert_before (CSequenceIterator* iterator, void* value)
{
    return c_sequence_iterator_insert (iterator, value, false);
}

int c_sequence_iterator_insert_after (CSequenceIterator* iterator, void* value)
{
    return c_sequence_iterator_insert (iterator, value, true);
}

int c_sequence_iterator_replace (CSequenceIterator* iterator, void* value)
{
    void* oldValue;
    if (c_sequence_iterator_require_current (iterator) != 0)
        return -1;
    oldValue = iterator->current->value;
    iterator->current->value = value;
    ++iterator->sequence->version;
    iterator->expectedVersion = iterator->sequence->version;
    if (iterator->sequence->destroy != NULL && oldValue != value)
        iterator->sequence->destroy (oldValue);
    return 0;
}

static int c_sequence_iterator_remove_internal (CSequenceIterator* iterator, bool destroy, void** value)
{
    CSequenceNode* current;
    if (c_sequence_iterator_require_current (iterator) != 0)
        return -1;
    current = iterator->current;
    iterator->previous = c_sequence_node_previous_internal (current);
    iterator->next = c_sequence_node_next_internal (current);
    iterator->current = NULL;
    iterator->state = C_SEQUENCE_ITERATOR_REMOVED;
    c_sequence_remove_node_internal (iterator->sequence, current, destroy, value);
    iterator->expectedVersion = iterator->sequence->version;
    return 0;
}

int c_sequence_iterator_remove (CSequenceIterator* iterator)
{
    return c_sequence_iterator_remove_internal (iterator, true, NULL);
}

int c_sequence_iterator_steal (CSequenceIterator* iterator, void** value)
{
    return c_sequence_iterator_remove_internal (iterator, false, value);
}

int c_sequence_iterator_is_begin (const CSequenceIterator* iterator, bool* result)
{
    if (iterator == NULL || result == NULL || c_sequence_iterator_validate (iterator) != 0) {
        errno = EINVAL;
        return -1;
    }
    *result = iterator->state == C_SEQUENCE_ITERATOR_BEFORE ||
              (iterator->state == C_SEQUENCE_ITERATOR_CURRENT &&
               iterator->current == c_sequence_node_first_internal (iterator->sequence));
    return 0;
}

int c_sequence_iterator_is_end (const CSequenceIterator* iterator, bool* result)
{
    if (iterator == NULL || result == NULL || c_sequence_iterator_validate (iterator) != 0) {
        errno = EINVAL;
        return -1;
    }
    *result = iterator->state == C_SEQUENCE_ITERATOR_AFTER ||
              (iterator->state == C_SEQUENCE_ITERATOR_CURRENT &&
               iterator->current == c_sequence_node_last_internal (iterator->sequence));
    return 0;
}

CSequence* c_sequence_iterator_sequence (const CSequenceIterator* iterator)
{
    if (iterator == NULL || c_sequence_iterator_validate (iterator) != 0)
        return NULL;
    return iterator->sequence;
}

static int c_sequence_iterator_position_for_insert (const CSequenceIterator* iterator, size_t* position)
{
    if (c_sequence_iterator_validate (iterator) != 0 || position == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (iterator->state == C_SEQUENCE_ITERATOR_CURRENT) {
        *position = c_sequence_node_position_internal (iterator->current);
        return 0;
    }
    if (iterator->state == C_SEQUENCE_ITERATOR_BEFORE) {
        *position = 0;
        return 0;
    }
    if (iterator->state == C_SEQUENCE_ITERATOR_AFTER) {
        *position = iterator->sequence->size;
        return 0;
    }
    if (iterator->state == C_SEQUENCE_ITERATOR_REMOVED) {
        if (iterator->next != NULL) {
            *position = c_sequence_node_position_internal (iterator->next);
        } else if (iterator->previous != NULL) {
            *position = c_sequence_node_position_internal (iterator->previous) + 1u;
        } else {
            *position = 0;
        }
        return 0;
    }
    errno = EINVAL;
    return -1;
}

int c_sequence_iterator_compare (const CSequenceIterator* left, const CSequenceIterator* right, int* order)
{
    size_t leftPosition;
    size_t rightPosition;

    if (left == NULL || right == NULL || order == NULL || c_sequence_iterator_validate (left) != 0 ||
        c_sequence_iterator_validate (right) != 0 || left->sequence != right->sequence ||
        c_sequence_iterator_position_for_insert (left, &leftPosition) != 0 ||
        c_sequence_iterator_position_for_insert (right, &rightPosition) != 0) {
        errno = EINVAL;
        return -1;
    }
    if (leftPosition < rightPosition) {
        *order = -1;
    } else if (leftPosition > rightPosition) {
        *order = 1;
    } else {
        *order = 0;
    }
    return 0;
}

int c_sequence_iterator_move_to (CSequenceIterator* source, CSequenceIterator* destination)
{
    CSequenceNode* moved = NULL;
    size_t         destinationIndex;

    if (source == NULL || destination == NULL || c_sequence_iterator_require_current (source) != 0 ||
        c_sequence_iterator_validate (destination) != 0 ||
        c_sequence_iterator_position_for_insert (destination, &destinationIndex) != 0) {
        errno = EINVAL;
        return -1;
    }
    if (c_sequence_move_node_internal (destination->sequence, destinationIndex, source->sequence, source->current,
                                       &moved) != 0) {
        return -1;
    }
    source->sequence = destination->sequence;
    source->current = moved;
    source->previous = NULL;
    source->next = NULL;
    source->state = C_SEQUENCE_ITERATOR_CURRENT;
    source->expectedVersion = source->sequence->version;
    destination->expectedVersion = destination->sequence->version;
    return 0;
}

int c_sequence_iterator_swap (CSequenceIterator* left, CSequenceIterator* right)
{
    void* value;

    if (left == NULL || right == NULL || c_sequence_iterator_require_current (left) != 0 ||
        c_sequence_iterator_require_current (right) != 0 || left->sequence != right->sequence) {
        errno = EINVAL;
        return -1;
    }
    if (left->current == right->current) {
        return 0;
    }
    value = left->current->value;
    left->current->value = right->current->value;
    right->current->value = value;
    ++left->sequence->version;
    left->expectedVersion = left->sequence->version;
    right->expectedVersion = right->sequence->version;
    return 0;
}
