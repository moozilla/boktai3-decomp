#include "link/wireless/scene_pool.h"
s32 Mod(s32, s32);
u32 sub_08249498(u32, u32);
void ScenePool_ReadActorBounds(s32, u32 *, u32 *, u32 *);
s32 ScenePool_IsEntryInSpawnBand(struct ScenePoolManager *, s32, struct ScenePoolEntry *);
struct ScenePoolActor *ScenePool_FindFreeActorSlot(struct ScenePoolManager *);
void ScenePool_InitActorFromEntry(struct ScenePoolActor *, struct ScenePoolEntry *, u32);

void ScenePool_SpawnEntriesNearPlayers(struct ScenePoolManager *m)
{
    s32 i;
    u32 regions[2];
    m->firstId = 0;
    m->lastId = 0;
    for (i = 0; i < m->playerCount; i++)
        ScenePool_ReadActorBounds(i, &m->leftBounds[i], &m->rightBounds[i], regions);
    if (m->currentConfiguration == m->configuration && ScenePool_PlayerHasFlag(5))
        return;
    for (i = 0; i < m->playerCount; i++) {
        s32 k;
        s32 n;
        n = regions[0] == regions[1] ? 1 : 2;
        for (k = 0; k < n; k++) {
            u32 *region = &regions[k];
            u32 *bucketCount = &m->registry.bucketCount;
            u32 hash = sub_08249498(*region, *bucketCount);
            struct HashNode *node = m->registry.buckets[hash];
            if (node) {
                u32 *seen = m->seenIds;
                do {
                    struct ScenePoolEntry *e = (struct ScenePoolEntry *)node->value;
                    u32 idx = e->index;
                    if (!(seen[idx >> 5] & (1 << Mod(idx, 0x20)))) {
                        if (ScenePool_IsEntryInSpawnBand(m, i, e)) {
                            struct ScenePoolActor *slot = ScenePool_FindFreeActorSlot(m);
                            if (slot) {
                                u32 idx2 = e->index;
                                seen[idx2 >> 5] |= 1 << Mod(idx2, 0x20);
                                ScenePool_InitActorFromEntry(slot, e, e->index);
                                if (m->firstId > e->index)
                                    m->firstId = e->index;
                                if (m->lastId < e->index)
                                    m->lastId = e->index;
                            }
                        }
                    }
                    node = node->next;
                } while (node);
            }
        }
    }
}
