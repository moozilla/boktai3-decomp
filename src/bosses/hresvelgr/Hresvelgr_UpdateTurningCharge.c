#include "global.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/motion/scene_facing.h"
#include "player/player.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
// confidence=low: charges along the facing axis, turning by a random signed offset on contact.
void Hresvelgr_SetAnimation(void *, void *, void *, u32, u32, u32);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_SetHeadingVelocity(void *, u32);
s32 Math_StepTowardTarget(s32, s32, s32);
static inline void SetHeading(struct HresvelgrTravelActor *actor, s32 heading)
{
    actor->body.direction = heading;
    actor->facing4 = SceneFacing_FourWay(actor->body.direction);
    actor->facing8 = SceneFacing_EightWay(actor->body.direction);
}
static inline u8 PlayerCanMove(struct Player *p, u32 mask)
{
    u8 result;
    u32 flags = p->statusFlags & mask;
    result = 0;
    if (!flags)
        result = 1;
    return result;
}
static inline u8 OutsideChargeBounds(struct HresvelgrTravelActor *actor)
{
    u8 result = 0;
    if (actor->body.position.x > 0x1400 || actor->body.position.z > 0x1400)
        result = 1;
    return result;
}
static inline s32 RandomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(const u16 *)(offset + RANDOM_TABLE_ADDR);
}
void Hresvelgr_UpdateTurningCharge(struct HresvelgrTravelActor *actor)
{
    struct BossActionState *action = &actor->action;
    struct HresvelgrTravelActor *p;
    if (actor->changed) {
        actor->changed = 0;
        ActionState_Reset(action);
        actor->turn = 0;
        SetHeading(actor, actor->targetHeading);
        Sound_PlaySong(0x3db);
        Sound_PlaySong(0x4d3);
    }
    Hresvelgr_SetFlags(actor, 0x20008);
    if (!(u8)Callback_InvokeActor(actor, actor->callback)) {
        if (actor->contactFlags & 16)
            ActionState_SetState(action, 1);
        switch (action->state) {
            case 0:
                p = actor;
                if (!action->frame) {
                    Hresvelgr_SetAnimation(p, &p->animation, &p->animationData, 2, 1, 0);
                    action->frame = 1;
                } else {
                    Hresvelgr_SetHeadingVelocity(p, 32);
                    if (!p->turn) {
                        u32 side = p->side;
                        struct SceneVec *target = p->origin;
                        u32 direction = ((p->targetHeading + 96) >> 6) & 3;
                        if (!side) {
                            if (direction != 3)
                                p->body.motion.z +=
                                    Math_StepTowardTarget(p->body.position.z, target->z, 10) -
                                    p->body.position.z;
                        } else if (direction)
                            p->body.motion.x +=
                                Math_StepTowardTarget(p->body.position.x, target->x, 10) -
                                p->body.position.x;
                    }
                    if (p->targetDistance <= 0x3fff) {
                        if (PlayerCanMove(p->player, 0x40000))
                            Hresvelgr_SetFlags(p, 0x20000000);
                        p->finished = 1;
                        ActionState_SetState(action, 2);
                    } else if (OutsideChargeBounds(p))
                        ActionState_SetState(action, 2);
                }
                break;
            case 1:
                p = actor;
                if (!action->frame) {
                    if (!p->turn)
                        p->turn = (((RandomValue() >> 3) % 2) << 5) - 16;
                    SetHeading(p, p->turn + p->body.direction);
                    action->frame++;
                } else if (action->frame > 4)
                    ActionState_SetState(action, 0);
                else
                    action->frame++;
                break;
            case 2:
                p = actor;
                p->finished = 1;
                break;
        }
    }
}
