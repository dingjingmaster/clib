#include <clib/slist.h>

int main (void)
{
    CSList* list = c_slist_new (0);
    c_slist_free (list);
    return 0;
}
