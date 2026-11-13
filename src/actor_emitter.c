#include "actor_emitter.h"

s32 Modifier_IsFirstSourceReady(struct ActorEmitter *emitter)
{
    if (emitter->active != 0 && emitter->timer == 0 && emitter->blocked != 1)
        return 1;
    return 0;
}

void CallbackList_SubtractClampedValue(struct ScenePoolActor *list, struct ActorEmitter *reduction,
                                       s32 amount)
{
    if (amount <= 0) {
        amount = reduction->cost;
        amount = CallbackList_RunMatchingState(list, amount, 9);
    }
    list->timerA -= amount;
    if ((s16)list->timerA < 0)
        list->timerA = 0;
}

s32 ActorEmitter_TryEmit(struct ActorEmitter *emitter)
{
    struct ScenePoolTaskActor *owner;
    struct ScenePoolActor *actor;
    s32 cost;
    struct ScenePoolVec32 velocity;
    s32 height;
    if (!(u8)Modifier_IsFirstSourceReady(emitter))
        goto fail;
    owner = emitter->owner;
    actor = &owner->body;
    cost = CallbackList_RunMatchingState(actor, emitter->cost, 9);
    if ((s16)owner->body.timerA < cost)
        goto fail;
    velocity.x = owner->collisionInfo.emissionVelocity;
    velocity.y = 0;
    velocity.z = 0;
    height = actor->restrictionMetric - 0x16000;
    if (NativeEffect_CreateFromProfile(&owner->body.position, height, &velocity,
                                       owner->body.emissionProfile, owner->group + 1, 0, 1, 0) >= 0)
        goto success;
fail:
    return 0;
success:
    CallbackList_SubtractClampedValue(actor, emitter, cost);
    emitter->timer = emitter->duration;
    return 1;
}

s32 ActorEmitter_TryEmitLow(struct ActorEmitter *emitter)
{
    struct ScenePoolTaskActor *owner;
    struct ScenePoolActor *actor;
    s32 cost;
    struct ScenePoolVec32 velocity;
    s32 height;
    if (!(u8)Modifier_IsFirstSourceReady(emitter))
        goto fail;
    owner = emitter->owner;
    actor = &owner->body;
    cost = CallbackList_RunMatchingState(actor, emitter->cost, 9);
    if ((s16)owner->body.timerA < cost)
        goto fail;
    velocity.x = owner->collisionInfo.emissionVelocity;
    velocity.y = 0;
    velocity.z = 0;
    height = actor->restrictionMetric - 0x12000;
    if (NativeEffect_CreateFromProfile(&owner->body.position, height, &velocity,
                                       owner->body.emissionProfile, owner->group + 1, 0, 1, 0) >= 0)
        goto success;
fail:
    return 0;
success:
    CallbackList_SubtractClampedValue(actor, emitter, cost);
    {
        u16 *timer = &ActorEmitter_Action(&owner->body)->chargeTimer;
        *timer = 0;
    }
    emitter->timer = emitter->duration;
    return 1;
}

s32 ActorEmitter_UpdateAnimation(struct ActorEmitter *emitter)
{
    struct ScenePoolTaskActor *owner;
    struct ScenePoolActor *actor;
    s32 cost;
    s16 position[3];
    s16 *pos;
    if (!(u8)Modifier_IsFirstSourceReady(emitter))
        return 0;
    owner = emitter->owner;
    actor = &owner->body;
    cost = CallbackList_RunMatchingState(actor, emitter->cost, 9);
    if ((s16)owner->body.timerA < cost)
        return 0;
    if (emitter->entered) {
        Anim_SetKeyframes(&owner->body.emitterAnimation, owner->body.emitterAnimationResource,
                          emitter->keyframeSelection, 1, 0);
        if (LinkParticipant_IsLocallySelected(owner))
            Sound_PlaySong(0x93);
        emitter->entered = 0;
    }
    CallbackList_SubtractClampedValue(actor, emitter, cost);
    Anim_Step(&owner->body.emitterAnimation, owner->body.emitterAnimationResource);
    pos = position;
    Character_GetHeightAdjustedPosition(actor, pos);
    {
        struct ScenePoolContact *contact = &emitter->contact;
        SpatialIndex_SetPosition(contact, position[0], pos[1], pos[2]);
        SpatialIndex_InsertEntry(contact);
    }
    return 1;
}

s32 ActorEmitter_TryEmitPair(struct ActorEmitter *emitter)
{
    struct ScenePoolTaskActor *owner;
    struct ScenePoolActor *actor;
    s32 cost, height;
    struct ScenePoolVec32 velocity;
    if (!(u8)Modifier_IsFirstSourceReady(emitter))
        goto fail;
    owner = emitter->owner;
    actor = &owner->body;
    cost = CallbackList_RunMatchingState(actor, emitter->cost, 9);
    if ((s16)owner->body.timerA < cost)
        goto fail;
    velocity.x = owner->collisionInfo.emissionVelocity;
    velocity.y = 0;
    velocity.z = 0;
    if (emitter->kind == 4)
        height = actor->restrictionMetric - 0x8000;
    else
        height = actor->restrictionMetric - 0x16000;
    if (NativeEffect_CreateFromProfile(&actor->position, height, &velocity, actor->emissionProfile,
                                       owner->group + 1, 1, 2, 0) >= 0)
        goto success;
fail:
    return 0;
success:
    NativeEffect_CreateFromProfile(&actor->position, height, &velocity, actor->emissionProfile,
                                   owner->group + 1, 0, 1, 1);
    CallbackList_SubtractClampedValue(actor, emitter, cost);
    emitter->timer = emitter->duration;
    return 1;
}

s32 ActorEmitter_TryEmitAnimatedPair(struct ActorEmitter *emitter)
{
    struct ScenePoolTaskActor *owner;
    struct ScenePoolActor *actor;
    s32 height, cost;
    struct ScenePoolVec32 velocity;
    if (!(u8)Modifier_IsFirstSourceReady(emitter))
        goto fail;
    owner = emitter->owner;
    actor = &owner->body;
    cost = CallbackList_RunMatchingState(actor, emitter->cost, 9);
    if ((s16)owner->body.timerA < cost)
        goto fail;
    velocity.x = owner->collisionInfo.emissionVelocity;
    velocity.y = 0;
    velocity.z = 0;
    height = actor->restrictionMetric - 0x8000;
    if (NativeEffect_CreateFromProfile(&owner->body.position, height, &velocity,
                                       owner->body.emissionProfile, owner->group + 1, 1, 2, 0) >= 0)
        goto success;
fail:
    return 0;
success:
    NativeEffect_CreateFromProfile(&owner->body.position, height, &velocity,
                                   owner->body.emissionProfile, owner->group + 1, 0, 1, 1);
    Anim_SetKeyframes(&owner->body.emitterAnimation, owner->body.emitterAnimationResource,
                      emitter->keyframeSelection, 2, 0);
    CallbackList_SubtractClampedValue(actor, emitter, cost);
    emitter->timer = emitter->duration;
    return 1;
}

void ActorEffect_EmitOffsetPair(void *owner, void *unused, struct ActorEmitter *source,
                                u32 callbackAddress, u32 kind)
{
    s16 position[4];
    struct ActorEmitterExtent extent, offset;
    Character_GetHeightAdjustedPosition(owner, position);
    extent.xy.first = 24;
    extent.xy.second = 2;
    extent.z.first = 12;
    offset.xy.first = 32;
    offset.xy.second = -extent.xy.second;
    offset.z.first = -extent.z.first;
    SpatialIndex_InitEntry(&source->contact, position, &extent, &offset, 12, kind, 5,
                           source->contactId, 30, (void *)callbackAddress, owner);
}

void ActorAction_InitializeMode(struct ScenePoolActor *host, void *owner)
{
    struct ScenePoolModifierSource *source = &host->modifierSource;
    struct ActorEmitter *action = ActorEmitter_Action(host);
    u16 *params;
    action->callback = 0;
    action->active = 0;
    action->owner = owner;
    params = (void *)&action->parameter4;
    Memory_Clear(params, 16);
    ScriptRecord_FindExtendedModifier(params, source->kind);
    switch (action->kind) {
        case 0:
            action->callback = ActorEmitter_TryEmit;
            action->entered = 1;
            action->modeAnimation = 6;
            action->keyframeSelection = 0xffff;
            action->active = 1;
            break;
        case 1:
            action->callback = ActorEmitter_TryEmitPair;
            action->entered = 1;
            action->modeAnimation = 7;
            action->keyframeSelection = 0xffff;
            action->active = 1;
            break;
        case 2:
            action->callback = ActorEmitter_TryEmitLow;
            action->entered = 1;
            action->modeAnimation = 8;
            action->keyframeSelection = 0xffff;
            action->active = 1;
            break;
        case 3:
            action->callback = ActorEmitter_TryEmitAnimatedPair;
            action->entered = 1;
            action->modeAnimation = 9;
            action->keyframeSelection = 30;
            action->active = 1;
            break;
        case 4:
            action->callback = ActorEmitter_TryEmitPair;
            action->entered = 1;
            action->modeAnimation = 10;
            action->keyframeSelection = 0xffff;
            action->active = 1;
            break;
        case 5:
            action->callback = ActorEmitter_UpdateAnimation;
            action->entered = 1;
            action->modeAnimation = 11;
            action->keyframeSelection = 31;
            action->active = 1;
            break;
    }
}
