#include "dataset.h"

#include <clib/memory.h>

#include "internal/portability/atomic.h"

#include <errno.h>
#include <stddef.h>

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CDataSetItem     CDataSetItem;
typedef struct _CDataSetRecord   CDataSetRecord;
typedef struct _CDataSetSnapshot CDataSetSnapshot;
/* NOLINTEND(bugprone-reserved-identifier) */

struct _CDataSetItem
{
    CQuark              key;
    void*               data;
    CDataSetDestroyFunc destroy;
    CDataSetItem*       next;
};

struct _CDataSetRecord
{
    const void*     location;
    CDataSetItem*   items;
    CDataSetRecord* next;
};

struct _CDataSetSnapshot
{
    CQuark key;
    void*  data;
};

static CInternalAtomicUint32 gsDatasetLock = 0;
static CDataSetRecord*       gsDatasetRecords = NULL;

static void c_dataset_lock (void)
{
    uint32_t expected;

    for (;;) {
        expected = 0;
        if (c_internal_atomic_uint32_compare_exchange (&gsDatasetLock, &expected, 1)) {
            return;
        }
    }
}

static void c_dataset_unlock (void)
{
    c_internal_atomic_uint32_store (&gsDatasetLock, 0);
}

static CDataSetRecord* c_dataset_find_record (const void* location, CDataSetRecord** previous)
{
    CDataSetRecord* current = gsDatasetRecords;
    CDataSetRecord* prior = NULL;

    while (current != NULL) {
        if (current->location == location) {
            if (previous != NULL) {
                *previous = prior;
            }
            return current;
        }
        prior = current;
        current = current->next;
    }

    if (previous != NULL) {
        *previous = prior;
    }
    return NULL;
}

static CDataSetItem* c_dataset_find_item (CDataSetRecord* record, CQuark key, CDataSetItem** previous)
{
    CDataSetItem* current = record == NULL ? NULL : record->items;
    CDataSetItem* prior = NULL;

    while (current != NULL) {
        if (current->key == key) {
            if (previous != NULL) {
                *previous = prior;
            }
            return current;
        }
        prior = current;
        current = current->next;
    }

    if (previous != NULL) {
        *previous = prior;
    }
    return NULL;
}

static bool c_dataset_valid_arguments (const void* location, CQuark key)
{
    if (location == NULL || key == C_QUARK_INVALID) {
        errno = EINVAL;
        return false;
    }
    return true;
}

static void c_dataset_destroy_item (CDataSetItem* item)
{
    if (item->destroy != NULL) {
        item->destroy (item->data);
    }
    c_free (item);
}

void* c_dataset_get_data (const void* location, CQuark key)
{
    CDataSetRecord* record;
    CDataSetItem*   item;
    void*           data = NULL;

    if (!c_dataset_valid_arguments (location, key)) {
        return NULL;
    }

    c_dataset_lock ();
    record = c_dataset_find_record (location, NULL);
    item = c_dataset_find_item (record, key, NULL);
    if (item != NULL) {
        data = item->data;
    }
    c_dataset_unlock ();
    return data;
}

int c_dataset_set_data_full (const void* location, CQuark key, void* data, CDataSetDestroyFunc destroy)
{
    CDataSetRecord*     record;
    CDataSetItem*       item;
    CDataSetItem*       newItem = NULL;
    void*               oldData = NULL;
    CDataSetDestroyFunc oldDestroy = NULL;

    if (!c_dataset_valid_arguments (location, key)) {
        return -1;
    }
    if (data == NULL) {
        return c_dataset_remove_data (location, key);
    }

    c_dataset_lock ();
    record = c_dataset_find_record (location, NULL);
    item = c_dataset_find_item (record, key, NULL);
    if (item == NULL) {
        newItem = (CDataSetItem*)c_malloc (sizeof (*newItem));
        if (newItem == NULL) {
            c_dataset_unlock ();
            errno = ENOMEM;
            return -1;
        }
        if (record == NULL) {
            record = (CDataSetRecord*)c_malloc (sizeof (*record));
            if (record == NULL) {
                c_free (newItem);
                c_dataset_unlock ();
                errno = ENOMEM;
                return -1;
            }
            record->location = location;
            record->items = NULL;
            record->next = gsDatasetRecords;
            gsDatasetRecords = record;
        }
        newItem->key = key;
        newItem->data = data;
        newItem->destroy = destroy;
        newItem->next = record->items;
        record->items = newItem;
    } else {
        oldData = item->data;
        oldDestroy = item->destroy;
        item->data = data;
        item->destroy = destroy;
    }
    c_dataset_unlock ();

    if (oldDestroy != NULL) {
        oldDestroy (oldData);
    }
    return 0;
}

int c_dataset_set_data (const void* location, CQuark key, void* data)
{
    return c_dataset_set_data_full (location, key, data, NULL);
}

int c_dataset_remove_data (const void* location, CQuark key)
{
    CDataSetRecord*     record;
    CDataSetRecord*     previousRecord;
    CDataSetItem*       item;
    CDataSetItem*       previousItem;
    CDataSetDestroyFunc destroy = NULL;
    void*               data = NULL;

    if (!c_dataset_valid_arguments (location, key)) {
        return -1;
    }

    c_dataset_lock ();
    record = c_dataset_find_record (location, &previousRecord);
    item = c_dataset_find_item (record, key, &previousItem);
    if (item == NULL) {
        c_dataset_unlock ();
        return 0;
    }
    if (previousItem == NULL) {
        record->items = item->next;
    } else {
        previousItem->next = item->next;
    }
    if (record->items == NULL) {
        if (previousRecord == NULL) {
            gsDatasetRecords = record->next;
        } else {
            previousRecord->next = record->next;
        }
        c_free (record);
    }
    data = item->data;
    destroy = item->destroy;
    c_free (item);
    c_dataset_unlock ();

    if (destroy != NULL) {
        destroy (data);
    }
    return 0;
}

int c_dataset_destroy (const void* location)
{
    CDataSetRecord* record;
    CDataSetRecord* previousRecord;
    CDataSetItem*   item;

    if (location == NULL) {
        errno = EINVAL;
        return -1;
    }

    c_dataset_lock ();
    record = c_dataset_find_record (location, &previousRecord);
    if (record == NULL) {
        c_dataset_unlock ();
        return 0;
    }
    if (previousRecord == NULL) {
        gsDatasetRecords = record->next;
    } else {
        previousRecord->next = record->next;
    }
    item = record->items;
    c_free (record);
    c_dataset_unlock ();

    while (item != NULL) {
        CDataSetItem* next = item->next;
        c_dataset_destroy_item (item);
        item = next;
    }
    return 0;
}

int c_dataset_foreach (const void* location, CDataSetForeachFunc foreachFunc, void* userData)
{
    CDataSetRecord*   record;
    CDataSetItem*     item;
    CDataSetSnapshot* snapshot = NULL;
    size_t            count = 0;
    size_t            index = 0;

    if (location == NULL || foreachFunc == NULL) {
        errno = EINVAL;
        return -1;
    }

    c_dataset_lock ();
    record = c_dataset_find_record (location, NULL);
    for (item = record == NULL ? NULL : record->items; item != NULL; item = item->next) {
        ++count;
    }
    if (count != 0) {
        snapshot = (CDataSetSnapshot*)c_malloc_array (count, sizeof (*snapshot));
        if (snapshot == NULL) {
            c_dataset_unlock ();
            return -1;
        }
        for (item = record->items; item != NULL; item = item->next) {
            snapshot[index].key = item->key;
            snapshot[index].data = item->data;
            ++index;
        }
    }
    c_dataset_unlock ();

    for (index = 0; index < count; ++index) {
        foreachFunc (snapshot[index].key, snapshot[index].data, userData);
    }
    c_free (snapshot);
    return 0;
}
