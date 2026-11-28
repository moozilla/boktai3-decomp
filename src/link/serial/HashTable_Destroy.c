#include "global.h"
#include "link/serial/hash_table.h"
void Heap_Free(void *);

void HashTable_Destroy(struct HashTable *table)
{
    if (table->buckets != NULL) {
        Heap_Free(table->buckets);
        table->buckets = NULL;
    }
}
