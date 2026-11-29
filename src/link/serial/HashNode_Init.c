#include "global.h"
#include "link/serial/hash_table.h"

void HashNode_Init(struct HashNode *node, u32 key, u32 value)
{
    node->key = key;
    node->value = value;
    node->next = NULL;
}
