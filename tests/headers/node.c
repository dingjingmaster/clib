#include <clib/node.h>

int main (void)
{
    CNode* node = c_node_new (NULL, NULL);

    c_node_free (node);
    return 0;
}
