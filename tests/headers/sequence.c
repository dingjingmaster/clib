#include <clib/sequence.h>

int main (void)
{
    CSequence* sequence = c_sequence_new (NULL);

    c_sequence_free (sequence);
    return 0;
}
