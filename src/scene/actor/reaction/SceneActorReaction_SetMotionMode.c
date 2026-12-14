#include "engine/math/math_shift.h"
#include "scene/collision/scene_body_api.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/actor/scene_actor_damage_flash.h"
#include "global.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "engine/word_flags.h"

extern s16 gSineTable[];
static inline u8 Reaction_IsBlockedFlags(struct ChaseActor *actor, u32 flags)
{
    if (!actor)
        return 0;
    if (flags & 0x40)
        return 1;
    if (SceneActorChase_StatusFlags(actor, 0x20000))
        return 1;
    if (actor->base.health <= 0)
        return 1;
    return 0;
}

s32 SceneActorReaction_SetMotionMode(struct SceneActorBody *body, s32 mode, s32 amplitude)
{
    struct ChaseActor *actor = body->owner;
    struct SceneActorChaseGroup *group = &actor->group;
    struct ContactCollider *second = &actor->base.colliderB;
    struct ContactCollider *first = &actor->base.colliderA;
    if (ActorStatus_IsDown(actor))
        return 0;
    switch (mode) {
        case 0: {
            u16 motionMode = 0x8000;
            u16 active = actor->base.motionFlags & motionMode;
            u16 *motion = &actor->base.motionFlags;
            if (!active) {
                second->flags |= CONTACT_COLLIDER_DISABLED;
                first->flags |= CONTACT_COLLIDER_DISABLED;
                SceneActorChase_SetControl(actor, group->heldControl, 0x1F);
                Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
                {
                    u32 updated = (*motion | motionMode) | (active & motionMode);
                    *motion = updated;
                    if (updated) {
                        if (Reaction_IsBlockedFlags(actor, updated)) {
                            SceneActorDamage_MarkDown(actor, motion);
                        } else {
                            u32 statusMask = 0x803E;
                            if (statusMask & *motion) {
                                SceneActorDamage_ClearHitStart(motion, (*motion));
                                SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags,
                                                               ROOM_ACTOR_STATUS_ALTERNATE_PALETTE);
                                {
                                    struct SceneActorChaseTracking *tracking =
                                        &actor->base.tracking;
                                    s32 mask = ~0x10;
                                    tracking->flags &= mask;
                                }
                                {
                                    u32 test = 0x20;
                                    if (!(test & *motion))
                                        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags,
                                                                       0x80);
                                }
                                SceneActorChase_ClearWordFlags(&actor->base.statusFlags, 0x100004);
                                SceneActorChase_OrReactionFlags(actor, 0x400);
                                actor->base.hitResultFlags = 0;
                                {
                                    u32 mask = 0x2000;
                                    actor->base.behaviorFlags |= mask;
                                }
                            } else
                                SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x2000);
                        }
                    } else
                        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x2000);
                }
            }
            actor->base.secondaryMotion.x = 0;
            actor->base.secondaryMotion.y = 0;
            actor->base.secondaryMotion.z = 0;
            first->responseParameter = 0;
            if (amplitude) {
                actor->base.reactionSoundVariant = amplitude;
                actor->base.hitResultFlags = 1;
                actor->base.hitOwners = 1;
                actor->base.hitReactionFlags = 2;
                actor->base.hitAttributes = 1;
                SceneActorChase_OrReactionFlags(actor, 0x20);
            } else {
                actor->base.reactionSoundVariant = 0;
                actor->base.hitResultFlags = 0;
                actor->base.hitOwners = 0;
                actor->base.hitReactionFlags = 0;
                actor->base.hitAttributes = 0;
            }
            break;
        }

        case 1:
            HalfwordFlags_And(&second->flags, ~4);
            HalfwordFlags_And(&first->flags, ~4);
            HalfwordFlags_And(&actor->base.motionFlags, ~0x8000);
            {
                u8 *dir = &actor->base.body.direction;
                struct ContactPosition *motion = &actor->base.secondaryMotion;
                u8 direction = *dir;
                motion->x =
                    Math_ShiftTowardZero(gSineTable[(direction + 64) & 255] * amplitude, 12);
                motion->y = 0;
                motion->z = Math_ShiftTowardZero(gSineTable[direction] * amplitude, 12);
            }
            actor->base.secondaryMotion.y = 4;
            Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
            SceneActorChase_SetControl(actor, group->releaseControl, 0x20);
            break;
    }

    return 1;
}
