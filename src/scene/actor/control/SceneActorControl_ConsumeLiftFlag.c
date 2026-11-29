#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "player/player.h"
static inline u8 LiftFlag(struct SceneActorControlMotionState *state)
{
    u32 mask = 2;
    return SceneActorControl_TestFlags(state->flags3D4, mask);
}
void SceneActorControl_ConsumeLiftFlag(struct ChaseActor *actor)
{
    struct SceneActorControlMotionState *state;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (!gPlayers[0])
        return;
    state = SceneActorControl_GetMotionState(actor);
    if (LiftFlag(state)) {
        u32 *flags = &state->flags3D4;
        u32 clearMask;
        struct SceneActorChaseTracking *tracking;
        clearMask = ~2;
        *flags &= clearMask;
        tracking = &actor->base.tracking;
        {
            u8 bit = 8;
            tracking->flags = bit | tracking->flags;
        }
        SceneActorChase_SetMotionFlags(actor, 0x100);
        SceneActorTerrain_EnterState(actor, 0, 0, 3);
    }
}
