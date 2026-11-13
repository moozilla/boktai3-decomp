#ifndef GUARD_ACTOR_EMITTER_H
#define GUARD_ACTOR_EMITTER_H
#include "scene_pool.h"
struct ActorEmitter {
    s32 (*callback)(struct ActorEmitter *);
    u8 parameter4, kind;
    u16 parameter6, cost, contactId;
    u16 parameterC, chargeTimer;
    u16 duration, parameter12;
    struct ScenePoolContact contact;
    u8 active, entered, unknown56, blocked;
    u16 timer, unknown5A, keyframeSelection, modeAnimation;
    struct ScenePoolTaskActor *owner;
};
struct ActorEmitterExtentPair {
    u32 first : 16;
    s32 second : 16;
};
struct ActorEmitterExtent {
    struct ActorEmitterExtentPair xy, z;
};
s32 Modifier_IsFirstSourceReady(struct ActorEmitter *);
void CallbackList_SubtractClampedValue(struct ScenePoolActor *, struct ActorEmitter *, s32);
s32 ActorEmitter_TryEmit(struct ActorEmitter *);
s32 ActorEmitter_TryEmitLow(struct ActorEmitter *);
s32 ActorEmitter_UpdateAnimation(struct ActorEmitter *);
s32 ActorEmitter_TryEmitPair(struct ActorEmitter *);
s32 ActorEmitter_TryEmitAnimatedPair(struct ActorEmitter *);
void ActorEffect_EmitOffsetPair(void *, void *, struct ActorEmitter *, u32, u32);
void ActorAction_InitializeMode(struct ScenePoolActor *, void *);
s32 CallbackList_RunMatchingState(void *, s32, s32);
s32 NativeEffect_CreateFromProfile(struct ScenePoolVec32 *, s32, struct ScenePoolVec32 *, void *,
                                   s32, s32, s32, s32);
u8 LinkParticipant_IsLocallySelected(struct ScenePoolTaskActor *);
void Character_GetHeightAdjustedPosition(void *, s16 *);
void SpatialIndex_SetPosition(void *, s32, s32, s32);
void SpatialIndex_InsertEntry(void *);
void SpatialIndex_InitEntry(void *, void *, void *, void *, u32, u32, u32, u32, u32, void *,
                            void *);
void ScriptRecord_FindExtendedModifier(void *, s32);
static inline struct ActorEmitter *ActorEmitter_Action(struct ScenePoolActor *actor)
{
    return (void *)&actor->actionCallback;
}
#endif
