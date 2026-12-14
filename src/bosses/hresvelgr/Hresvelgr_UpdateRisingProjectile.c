#include "global.h"
#include "scene/collision/contact_position.h"
#include "engine/math/scene_vec_polar.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/scene_facing.h"
// confidence=low: launches a moving projectile and approaches the elevated rest position.
void Hresvelgr_SetAnimation(void *, void *, void *, u32, u32, u32);
void Anim_SetFrameDurationScale(void *, u32);
void *Hresvelgr_CreateMovingProjectile(void *, void *, s32);
void Sound_PlaySong(u32);
s32 Math_StepTowardTarget(s32, s32, s32);
static inline void SetVector(struct ContactPosition *p, s32 x, s32 y, s32 z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}
static inline void CopyVector(struct ContactPosition *out, struct ContactPosition *source)
{
    *out = *source;
}
void Hresvelgr_UpdateRisingProjectile(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *saved = actor;
    struct BossActionState *action = &actor->action;
    u32 *flags;
    u32 mask;
    if (actor->base.actionChanged) {
        struct ContactPosition position;
        struct ContactPosition delta;
        actor->base.actionChanged = 0;
        actor->base.body.direction = actor->base.playerBearings[0];
        actor->base.animationFacing4 = SceneFacing_FourWay(actor->base.body.direction);
        actor->base.animationFacing8 = SceneFacing_EightWay(actor->base.body.direction);
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 25, 2, 4);
        Anim_SetFrameDurationScale(&actor->animation, 112);
        CopyVector(&position, &actor->animation.position);
        position.y += 512;
        SceneVec_SetPolarXZ(&delta, ((actor->side << 6) + 128) & 255, 4);
        delta.y = 48;
        Hresvelgr_CreateMovingProjectile(&position, &delta,
                                         1 - (actor->base.animationFacing4 >> 1));
        Sound_PlaySong(0x46e);
        ActionState_Reset(action);
        ActionState_SetState(action, 0);
    }
    switch (action->state) {
        case 0:
            if (saved->base.animationFinished)
                ActionState_AdvanceState(action);
            break;
        case 1:
            if (!action->frame) {
                SetVector(&actor->target, saved->base.body.position.x, 832,
                          saved->base.body.position.z);
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 4);
                action->frame++;
            }
            if (saved->base.body.position.y == actor->target.y)
                saved->base.actionFinished = 1;
            else
                saved->base.body.position.y =
                    Math_StepTowardTarget(saved->base.body.position.y, actor->target.y, 4);
            if (saved->base.animationFinished)
                Sound_PlaySong(0x3d9);
            Hresvelgr_SetFlags(saved, 0x8000000);
            break;
    }
    flags = &saved->base.actionFlags;
    actor->bodyHitDamage = 0;
    actor->lowerBodyHitDamage = 0;
    actor->bodyHitFlags = 0;
    actor->lowerBodyHitFlags = 0;
    mask = 12;
    *flags |= mask;
}
