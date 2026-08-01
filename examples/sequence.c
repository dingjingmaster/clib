#include <clib/sequence.h>

#include <stdio.h>
#include <stdlib.h>

static int* new_int (int value)
{
    int* result = (int*)malloc (sizeof (*result));

    if (result != NULL)
        *result = value;
    return result;
}

static int compare_int (const void* left, const void* right)
{
    int leftValue = *(const int*)left;
    int rightValue = *(const int*)right;

    return (leftValue > rightValue) - (leftValue < rightValue);
}

static void print_int (void* value, void* userData)
{
    (void)userData;
    printf ("%d ", *(int*)value);
}

int main (void)
{
    CSequence* backlog = c_sequence_new (free);
    CSequence* urgent = c_sequence_new (free);

    if (backlog == NULL || urgent == NULL) {
        c_sequence_free (backlog);
        c_sequence_free (urgent);
        return 1;
    }
    if (c_sequence_append (backlog, new_int (30)) != 0 || c_sequence_append (backlog, new_int (10)) != 0 ||
        c_sequence_append (backlog, new_int (20)) != 0 || c_sequence_sort (backlog, compare_int) != 0 ||
        c_sequence_move_range (urgent, 0, backlog, 0, 1) != 0 || !c_sequence_visit (urgent, print_int, NULL)) {
        c_sequence_free (backlog);
        c_sequence_free (urgent);
        return 1;
    }
    puts ("");
    c_sequence_free (backlog);
    c_sequence_free (urgent);
    return 0;
}
