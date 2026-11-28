#include "global.h"
#include "link/serial/hash_table.h"
void *Heap_Alloc(u32);
void Memory_Clear(void *, u32);

s32 HashTable_Init(struct HashTable *table, u32 bucketCount, u32 (*hash)(struct HashTable *, u32))
{
    u32 size;
    table->bucketCount = bucketCount;
    size = bucketCount * sizeof(struct HashNode *);
    table->buckets = Heap_Alloc(size);
    if (table->buckets == NULL)
        return -1;
    Memory_Clear(table->buckets, size);
    table->hash = hash;
    return 0;
}
