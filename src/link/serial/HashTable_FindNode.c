#include "global.h"
#include "link/serial/hash_table.h"

struct HashNode *HashTable_FindNode(struct HashTable *table, u32 key)
{
    struct HashNode **buckets = table->buckets;
    struct HashNode *node;
    if (buckets == NULL || table->hash == NULL)
        return NULL;
    for (node = buckets[table->hash(table, key)]; node != NULL; node = node->next) {
        if (HashNode_HasKey(node, key))
            return node;
    }
    return NULL;
}
