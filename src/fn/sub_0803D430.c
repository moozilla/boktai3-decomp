// MATCHING_CONCESSION: register-pinning
#include "scene_pool.h"
void ScenePool_SpawnEntriesNearPlayers(struct ScenePoolManager *);
void ScenePool_UpdateOccupiedActorSlots(struct ScenePoolManager *);
// confidence=low: records the position, map region and presence mask of each player (stopping
// at the first missing one), then spawns nearby entries and updates occupied actor slots.
s32 sub_0803D430(struct ScenePoolManager *m)
{
    register s32 i asm("r4");
    u32 *regions;
    register u32 *regionAddress asm("r3");
    u32 *mask;
    s32 *count;
    s32(*positions)[4];
    struct ScenePoolPlayer **players;
    m->playerCount = 0;
    m->playerMask = 0;
    regionAddress = m->regions;
    regions = regionAddress;
    asm volatile("" : : "r"(regionAddress));
    mask = &m->playerMask;
    positions = m->playerPositions;
    count = &m->playerCount;
    players = gParticipantActors;
    i = 0;
    do {
        u32 byteIndex = i * sizeof(u32);
        struct ScenePoolPlayer *player = *players;
        if (player == 0) {
            (*positions)[0] = 0;
            (*positions)[1] = 0;
            (*positions)[2] = 0;
            goto updateActors;
        }
        (*positions)[0] = player->position[0];
        (*positions)[1] = player->position[1];
        (*positions)[2] = player->position[2];
        {
            u32 region = ((u32)(*positions)[0]) >> 24;
            *(u32 *)((u8 *)regions + byteIndex) = region;
        }
        *mask |= 1 << i;
        (*count)++;
        positions++;
        players++;
        i++;
    } while (i < 2);

updateActors:
    ScenePool_SpawnEntriesNearPlayers(m);
    ScenePool_UpdateOccupiedActorSlots(m);
    return 0;
}
