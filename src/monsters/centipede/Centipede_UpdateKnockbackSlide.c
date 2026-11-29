#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_chase.h"
#define FIELD(p, o, T) (*(T *)((u8 *)(p) + (o)))
extern const s16 gUnk_086149C4[];
void Centipede_UpdateSegmentPositions(void *, s32, s32);
void Centipede_SelectWanderRoute(void *);
static inline s32 Scale(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}
void Centipede_UpdateKnockbackSlide(struct ChaseActor *actor)
{
    if (Chase_TakeArrived(actor)) {
        struct ContactPosition *velocity;
        u32 angle;
        u8 *direction;
        u32 factor, raw;
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        direction = &actor->base.reactionDirection;
        raw = FIELD(actor, 0x174, u16);
        velocity = &actor->base.secondaryMotion;
        angle = *direction;
        factor = raw >> 3;
        velocity->x = Scale(gUnk_086149C4[(angle + 64) & 255] * factor);
        velocity->y = 0;
        velocity->z = Scale(gUnk_086149C4[angle] * factor);
        actor->base.secondaryMotion.y = 0x20;
        actor->base.field2E8 = 2;
    }
    Centipede_UpdateSegmentPositions(actor, 6, 0x1000);
    if (Flags_MaskedWord(16, &actor->base.statusFlags)) {
        Centipede_SelectWanderRoute(actor);
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetState(actor, 0, 0, 2);
        Sound_PlaySong(983);
    } else {
        actor->base.counter2AC++;
    }
}
