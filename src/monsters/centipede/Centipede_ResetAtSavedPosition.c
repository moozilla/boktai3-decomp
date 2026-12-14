#include "monsters/centipede/centipede_body.h"
#include "global.h"
#include "scene/actor/scene_actor_reset.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
void Centipede_ResetRouteHistory(void *);
void Centipede_ResetSegmentPositions(void *, struct ContactPosition *);
void Centipede_SelectWanderRoute(void *);
void Centipede_ResetAtSavedPosition(struct ChaseActor *actor)
{
    struct TentacleBody *trail = actor->base.context;
    struct ContactPosition *saved;
    trail->attackFlags &= ~2;
    trail->blockedFrameCount = 0;
    trail->returnCell = 0;
    {
        u32 index = (gRandomIndex + 1) & 1023;
        u32 value;
        gRandomIndex = index;
        index *= 2;
        value = *(const u16 *)((u32)gRandomTable + index);
        trail->wanderDirection = 3 & value;
    }
    trail->spin = 0;
    trail->pulseSoundDelay = 0;
    saved = &trail->savedPosition;
    if (!actor->base.drawableKind)
        *(struct ContactPosition *)(actor->base.drawable + 0x1C) = *saved;
    else
        *(struct ContactPosition *)(actor->base.drawable + 0x40) = *saved;
    actor->base.body.position = trail->savedPosition;
    Centipede_ResetRouteHistory(actor);
    Centipede_ResetSegmentPositions(trail, &actor->base.body.position);
    Centipede_SelectWanderRoute(actor);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 2);
    SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
}
