#include "global.h"
#include "link/serial/hash_table.h"
// Finds the node for a key removes it and reinserts it under a new key keeping its value

s32 HashTable_RekeyNode(struct HashTable *table, u32 key, u32 newKey)
{
    struct HashNode *node = HashTable_FindNode(table, key);
    if (node == NULL)
        return -1;
    HashTable_RemoveKey(table, key);
    HashNode_Init(node, newKey, node->value);
    return HashTable_InsertNode(table, node);
}
