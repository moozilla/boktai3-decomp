#include "engine/word_flags.h"
#include "engine/math/math_shift.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "monsters/bat.h"
extern s16 gSineTable[];
static inline u8 Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}
void SceneActorControl_TickGroundBob(struct ChaseActor *actor)
{
    s32 delta;
    struct Bat *bat;
    bat = actor->base.context;
    if (SceneActor_ActionsBlocked(actor))
        return;
    {
        u32 *stateFlags;
        u32 roosting;
        {
            u32 *flags;
            u32 roostingMask = BAT_FLAG_ROOSTING;
            flags = &bat->flags;
            roosting = *flags & roostingMask;
            stateFlags = flags;
        }
        if (Test(roosting, ~0)) {
            actor->base.body.position.y = bat->roostGround + actor->base.heightOffset;
            return;
        }
        if ((s16)actor->base.heightOffset <= 259) {
            if (WordFlags_Has(BAT_FLAG_GROUNDED, stateFlags)) {
                actor->base.body.position.y = actor->base.groundHeight;
                return;
            }
            actor->base.heightOffset += Math_ShiftTowardZero(gSineTable[bat->bobPhase], 9);
            if (bat->bobPhase <= 63) {
                bat->bobPhase++;
            }
        }
    }
    {
        s32 currentGround = actor->base.groundHeight;
        s32 raisedY = actor->base.body.position.y - 260;
        delta = currentGround - raisedY;
    }
    if (abs(delta) > 16) {
        if (delta < 0) {
            actor->base.heightOffset -= 2;
        } else {
            actor->base.heightOffset += 2;
        }
    }
    if (actor->base.groundHeight != bat->previousGround)
        actor->base.heightOffset -= actor->base.groundHeight - bat->previousGround;
    actor->base.body.position.y = actor->base.groundHeight + actor->base.heightOffset;
    {
        struct SceneActorRegistrySequenceDrawable *drawable = actor->base.drawable;
        drawable->position.y -= Math_ShiftTowardZero(gSineTable[bat->bobPhase], 5);
    }
    if (bat->bobPhase > 64) {
        bat->bobPhase = 0;
    } else {
        bat->bobPhase += 8;
    }
    bat->previousGround = actor->base.groundHeight;
}
