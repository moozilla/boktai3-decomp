#include "global.h"
#include "link/serial/hash_table.h"

s32 HashTable_InsertNode(struct HashTable *table, struct HashNode *node)
{
    struct HashNode **buckets = table->buckets;
    u32 index;
    if (buckets == NULL || table->hash == NULL)
        return -1;
    index = table->hash(table, node->key);
    if (HashTable_FindNode(table, node->key) != NULL)
        return -2;
    node->next = buckets[index];
    buckets[index] = node;
    return 0;
}
