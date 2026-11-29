#include "global.h"
#include "link/serial/hash_table.h"

s32 sub_08222504(struct HashTable *table, u32 key, u32 newKey)
{
    struct HashNode *node = HashTable_FindNode(table, key);
    if (node == NULL)
        return -1;
    HashTable_RemoveKey(table, key);
    HashNode_Init(node, newKey, node->value);
    return HashTable_InsertNode(table, node);
}
