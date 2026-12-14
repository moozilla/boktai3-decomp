#include "global.h"
#include "monsters/centipede/centipede_body.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_chase.h"
void Sound_PlaySong(u32);
u8 Centipede_RemoveLastSegment(void *);
// confidence=low: removes excess segments after damage and restores idle control.
static inline void ClearHalf(u16 *p, u32 mask)
{
    *p = mask & *p;
}
static inline void ClearWord(u32 *p, u32 mask)
{
    *p = mask & *p;
}
static inline u16 *MotionFlags(struct ChaseActor *actor)
{
    return &actor->base.motionFlags;
}
static inline void ClearMotionFlags(struct ChaseActor *actor, u32 mask)
{
    actor->base.motionFlags = mask & actor->base.motionFlags;
}
// gcse's PRE computes the field addresses of the idle-control stores above the trail loop
// (its stack slots follow the hash-table order of a 65-bucket table), and cse2 turns the
// motion-flags address into a copy of the one the head computed through MotionFlags.
u32 Centipede_RecoverFromSegmentLoss(struct ChaseActor *actor)
{
    struct TentacleBody *body = actor->base.context;
    s32 count;
    if (actor->base.reactionSoundVariant == 0)
        Sound_PlaySong(0x211);
    else
        Sound_PlaySong(0x19c);
    ClearHalf(MotionFlags(actor), ~0x100);
    {
        u16 bit = 4;
        bit |= body->attackFlags;
        body->attackFlags = bit;
    }
    body->hitReactionTimer = 240;
    {
        u16 value = actor->base.colliderA.responseValue + 30;
        actor->base.colliderA.responseValue = value;
    }
    body->pulseSoundDelay = 16;
    ClearWord(&actor->base.statusFlags, ~0x100000);
    ClearHalf(MotionFlags(actor), ~1);
    count = Div(actor->base.health, body->healthPerSegment);
    while (count < body->remainingSegments) {
        Centipede_RemoveLastSegment(actor);
        count++;
    }
    ClearMotionFlags(actor, ~0x20);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);
    Chase_SetBehavior(actor, 5);
    actor->base.body.direction = actor->base.tracking.heading;
    actor->base.animationDurationScale = 64;
    return 1;
}
