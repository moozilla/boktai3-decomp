#include "scene/actor/scene_actor_control_phase.h"
#include "engine/word_flags.h"
/* Bat_UpdateTimedResponseAnimation: Selects heading-dependent animation 11 and sets response flags at the 30 and 60 tick thresholds; response interpretation is provisional. */

void Bat_GetDirectionalVariant(u32, s32 *, s32 *);

void Bat_UpdateTimedResponseAnimation(struct ChaseActor *actor, s32 time)
{
    s32 variant, mirrored;
    if (actor->base.controlEntered)
        actor->base.controlEntered = 0;
    Bat_GetDirectionalVariant(actor->base.body.direction, &variant, &mirrored);
    SceneActorAnimation_SelectExplicitVariant((struct RoomActor *)actor, 11, variant, mirrored);
    if (time <= 29)
        HalfwordFlags_Set(0x20, &actor->base.reactionFlags);
    if (time > 59)
        actor->base.stepDone = 1;
}
