#include "global.h"
#include "link/serial/hash_table.h"
s32 HashTable_RemoveKey(struct HashTable *table, u32 key)
{
    struct HashNode **buckets = table->buckets;
    struct HashNode *previous;
    struct HashNode *entry;
    u32 index;
    if (!buckets || !table->hash)
        return -1;
    index = table->hash(table, key);
    previous = 0;
    entry = buckets[index];
    while (entry) {
        if (HashNode_HasKey(entry, key)) {
            if (previous)
                previous->next = entry->next;
            else
                buckets[index] = entry->next;
            return 0;
        }
        previous = entry;
        entry = entry->next;
    }
    return -2;
}
