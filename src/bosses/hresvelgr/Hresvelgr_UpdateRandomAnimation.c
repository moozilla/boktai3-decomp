#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/scene_facing.h"
#include "effects/bat_flock.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);

static inline void SetHeading(struct HresvelgrTravelActor *actor, s32 angle)
{
    actor->base.body.direction = angle;
    actor->base.animationFacing4 = SceneFacing_FourWay(actor->base.body.direction);
    actor->base.animationFacing8 = SceneFacing_EightWay(actor->base.body.direction);
}

static inline void RestoreHeading(struct HresvelgrTravelActor *actor)
{
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        SetHeading(actor, actor->base.savedFacing);
    }
}

void Hresvelgr_UpdateRandomAnimation(struct HresvelgrTravelActor *actor, u32 tick)
{
    struct HresvelgrTravelActor *p = actor;
    struct HresvelgrTravelActor **actorRef;
    RestoreHeading(p);
    p->bodyHitDamage = 0;
    actorRef = &p;
    (*actorRef)->lowerBodyHitDamage = 0;
    (*actorRef)->bodyHitFlags = 0;
    (*actorRef)->lowerBodyHitFlags = 0;
    Hresvelgr_SetFlags(p, 12);
    if (!(tick & 7)) {
        s32 animation;
        s32 random;
        gRandomIndex = (gRandomIndex + 1) & 0x3ff;
        random = *(u16 *)(RANDOM_TABLE_ADDR + (gRandomIndex << 1));
        animation = (random >> 3) % 5 + 27;
        Hresvelgr_SetAnimation(*actorRef, &(*actorRef)->animation, &(*actorRef)->animationData,
                               animation, 2, 4);
    }
}
