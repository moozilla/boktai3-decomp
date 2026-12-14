#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "player/player.h"
#include "monsters/bat.h"
static inline u8 Bat_IsRoosting(struct Bat *bat)
{
    u32 mask = BAT_FLAG_ROOSTING;
    return SceneActorControl_TestFlags(bat->flags, mask);
}
void Bat_LeaveRoost(struct ChaseActor *actor)
{
    struct Bat *bat;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (!gPlayers[0])
        return;
    bat = actor->base.context;
    if (Bat_IsRoosting(bat)) {
        u32 *flags = &bat->flags;
        u32 clearMask;
        struct SceneActorChaseTracking *tracking;
        clearMask = ~BAT_FLAG_ROOSTING;
        *flags &= clearMask;
        tracking = &actor->base.tracking;
        {
            u8 bit = 8;
            tracking->flags = bit | tracking->flags;
        }
        SceneActorChase_SetMotionFlags(actor, 0x100);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 3);
    }
}
