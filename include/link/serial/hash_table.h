#ifndef GUARD_HASH_TABLE_H
#define GUARD_HASH_TABLE_H

#include "global.h"

/* A chained hash table; the caller supplies the bucket function. */
struct HashNode {
    u32 key;
    u32 value;
    struct HashNode *next;
};

struct HashTable {
    u32 bucketCount;
    struct HashNode **buckets;
    u32 (*hash)(struct HashTable *, u32);
};

static inline u8 HashNode_HasKey(struct HashNode *node, u32 key)
{
    u32 value = node->key;
    u8 result = 0;
    if (value == key)
        result = 1;
    return result;
}

s32 HashTable_Init(struct HashTable *table, u32 bucketCount,
                   u32 (*hash)(struct HashTable *, u32));
void HashTable_Destroy(struct HashTable *table);
void HashNode_Init(struct HashNode *node, u32 key, u32 value);
s32 HashTable_InsertNode(struct HashTable *table, struct HashNode *node);
s32 HashTable_RemoveKey(struct HashTable *table, u32 key);
struct HashNode *HashTable_FindNode(struct HashTable *table, u32 key);

#endif
