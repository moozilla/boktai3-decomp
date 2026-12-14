#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_placement.h"
static inline void SetFlags(struct RoomActor *actor, u16 mask)
{
    actor->motionFlags = mask | actor->motionFlags;
}
s32 SceneActorPlacement_ResetStateThree(struct RoomActor *actor)
{
    if (actor->hitReactionFlags & 0x40000)
        SetFlags(actor, 0x20);
    SceneActorChase_SetControl((struct ChaseActor *)actor, actor->onReaction, 0x12);
    SceneActorTerrain_EnterState((struct ChaseActor *)actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    SceneActorChase_AndWordFlags(&actor->statusFlags, ~ROOM_ACTOR_STATUS_INTERACTING);
    SceneActorPlacement_ClearFlags(&actor->reactionFlags, 0xFFFFF636);
    return 1;
}
