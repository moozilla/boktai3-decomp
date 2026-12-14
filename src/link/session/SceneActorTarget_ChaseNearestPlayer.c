#include "scene/actor/scene_actor_placement.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "player/player_slot_status.h"
#include "global.h"
#include "scene/areas/area_effect_link.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/actor/scene_actor_reset.h"
// finds the nearest eligible player and starts moving toward it; returns 1 if one was found

static inline u32 Test(u32 value, u32 mask)
{
    return value & mask;
}
static inline s32 FindNearestEligiblePlayer(struct ChaseActor *actor)
{
    struct ContactPosition delta;
    s32 bestDistance = 0x7FFFFFFF;
    s32 best = -1;
    struct AreaEffectLinkState *session = gLinkSession;
    s32 count = -1;
    s32 i;
    if (session)
        count = session->participantCount;
    for (i = 0; i < count; i++) {
        struct Player *player = gPlayers[i];
        if (player && !PlayerSlot_ReadStatus(i, 8) &&
            !Player_ReadStatusBits(&player->statusFlags, 0x20000)) {
            s32 cell = SceneActorTerrain_GetCellIndex((void *)&player->body.position);
            struct TerrainCell *properties = SceneActorTerrain_GetCell(cell);
            if (!Test(properties->flags, 0x43)) {
                s32 distance;
                SceneActorTerrain_Subtract(&delta, (void *)&gPlayers[i]->body.position,
                                           &actor->base.body.position);
                distance = delta.x * delta.x + delta.z * delta.z;
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = i;
                }
            }
        }
    }
    return best;
}

static inline u8 MoveTo(struct ChaseActor *actor, struct SceneActorChaseGroup *group,
                        struct Player **slot)
{
    void *shape = group->route;
    struct ContactPosition *position = &actor->base.body.position;
    void *destination = &(*slot)->body.position;
    if (Nav_IsPositionInMesh(shape, position, destination)) {
        s32 result = Terrain_ApplyBlocked(shape, position, destination);
        if (result) {
            if (result != 2)
                Memory_Clear(&actor->base.body.motion, 8);
            return 1;
        }
    }
    SceneActorPlacement_ClearFlags(&actor->base.motionFlags, ~0x200);
    return 0;
}

// confidence=low: heads for the nearest eligible link player; FALSE when there is none.
u32 SceneActorTarget_ChaseNearestPlayer(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Player **slots;
    s32 best = FindNearestEligiblePlayer(actor);

    if (best < 0)
        return 0;
    slots = gPlayers;
    MoveTo(actor, group, &slots[best]);
    return 1;
}
