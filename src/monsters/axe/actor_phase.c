#include "global.h"
#include "player/player.h"
#include "monsters/axe/axe.h"
#include "monsters/axe/directional_sprite_state.h"
#include "engine/engine.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

static inline struct DirectionalSprite *ActorPhase_GetDrawable(struct ChaseActor *actor)
{
    return actor->base.drawable;
}

static inline void Axe_SetEffectFlags(u32 bits, struct Axe *axe)
{
    axe->flags |= bits;
}

static inline void clearFlags(u32 *p, u32 mask)
{
    *p &= ~mask;
}

void Axe_EmitTrailSprite(struct ChaseActor *, const struct ContactPosition *, u32);

void Axe_UpdateTrailColliders(struct ChaseActor *);

void Axe_UpdateAttackColliderPositions(struct ChaseActor *);

void Axe_ReleaseAuxiliarySprite(struct ChaseActor *);

void Axe_ResetRotation(struct ChaseActor *);

void Axe_UpdateTwinSpinAway(struct ChaseActor *actor, s32 frame)
{
    struct Axe *axe = actor->base.context;
    s32 angle;
    s32 next;
    if (SceneActorReaction_TakePrepared(actor)) {
        axe->twinSprite.flags |= 2;
        axe->twinFlags = 0;
        axe->trailHeading = 0;
        axe->trailPosition = axe->twinSprite.position;
        axe->trailAngle = axe->twinStartAngle;
        axe->trailSpinRate = 4;
        ActorShadow_Disable(axe->twinShadow);
        axe->twinSprite.flags = 1;
    }
    angle = axe->trailAngle;
    next = angle - axe->trailSpinRate;
    axe->trailAngle = next;
    if (angle < next)
        Sound_PlaySong(0x169);
    if (1 & frame && axe->trailSpinRate <= 19)
        axe->trailSpinRate++;
    Axe_EmitTrailSprite(actor, &axe->trailPosition, axe->trailAngle);
    Axe_UpdateTrailColliders(actor);
    Axe_UpdateAttackColliderPositions(actor);
    if (axe->twinSprite.flags & 1 && frame > 30) {
        Axe_ReleaseAuxiliarySprite(actor);
        SceneActorChase_SetControl(actor, Axe_ResetRotation, 0x34);
    }
}

u8 Axe_UpdateFlickerFromLit(u32 *, s32, s32, s32);

void Axe_SetAuxiliarySpriteParameters(void *, const u16 *, u32);

void Axe_UpdateTwinBlinkOut(struct ChaseActor *, s32);

void Axe_UpdateTwinFlash(struct ChaseActor *actor, s32 frame)
{
    struct Axe *axe = actor->base.context;
    u32 flags;
    if (SceneActorReaction_TakePrepared(actor)) {
        axe->twinFlags = 0;
        Axe_SetAuxiliarySpriteParameters(actor, axe->flashPalette, AXE_FLASH_PALETTE);
    }
    if (Axe_UpdateFlickerFromLit(&flags, frame, 10, 30)) {
        SceneActorChase_SetControl(actor, Axe_UpdateTwinBlinkOut, 0x30);
        Axe_SetAuxiliarySpriteParameters(actor, axe->blackPalette, AXE_BLACK_TRAIL_PALETTE);
    } else if (flags & 1) {
        Axe_SetAuxiliarySpriteParameters(actor, axe->blackPalette, AXE_BLACK_TRAIL_PALETTE);
    } else {
        Axe_SetAuxiliarySpriteParameters(actor, axe->flashPalette, AXE_FLASH_PALETTE);
    }
}

u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);

void Axe_UpdateTwinBlinkOut(struct ChaseActor *actor, s32 frame)
{
    struct Axe *axe = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor))
        axe->twinFlags = 0;
    if (Sprite_BlinkUntilExpired(&axe->twinSprite.flags, frame, 10, 30)) {
        Axe_ReleaseAuxiliarySprite(actor);
        SceneActorChase_SetControl(actor, Axe_ResetRotation, 0x34);
    }
}

void Axe_WaitToRelocate(struct ChaseActor *, s32);

void Axe_UpdateVanish(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor)) {
        ActorPhase_GetDrawable(actor)->flags |= 2;
        Axe_SetEffectFlags(AXE_FLAG_VANISHING, axe);
        Sound_PlaySong(0x16b);
        SceneActorPlacement_SetFlags(0x1800, &actor->base);
    }
    if ((s8)ActorPhase_GetDrawable(actor)->scaleX > 32) {
        ActorPhase_GetDrawable(actor)->scaleX -= 4;
    } else if ((s8)ActorPhase_GetDrawable(actor)->scaleX > 8) {
        ActorPhase_GetDrawable(actor)->scaleX -= 2;
        ActorPhase_GetDrawable(actor)->scaleY += 4;
        ActorShadow_Disable(actor->base.shadow);
    } else if ((s8)ActorPhase_GetDrawable(actor)->scaleY <= 119) {
        ActorPhase_GetDrawable(actor)->scaleY += 8;
        ActorShadow_Disable(actor->base.shadow);
    } else {
        ActorPhase_GetDrawable(actor)->flags = 1;
        SceneActorChase_SetControl(actor, Axe_WaitToRelocate, 0x24);
        ActorShadow_Disable(actor->base.shadow);
        Axe_SetEffectFlags(AXE_FLAG_HIDDEN, axe);
    }
}

void Axe_PickRelocationPoint(struct ChaseActor *, struct ContactPosition *, const void *,
                                      s32);

void Axe_UpdateReappear(struct ChaseActor *);

void Axe_WaitToRelocate(struct ChaseActor *actor, s32 frame)
{
    struct Axe *axe = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor)) {
        ActorPhase_GetDrawable(actor)->flags &= ~2;
        {
            struct ContactCollider *collision;
            (&actor->base.colliderB)->flags |= CONTACT_COLLIDER_DISABLED;
        }
        {
            struct ContactCollider *collision;
            (&actor->base.colliderA)->flags |= CONTACT_COLLIDER_DISABLED;
        }
    }
    ActorPhase_GetDrawable(actor)->flags |= 1;
    ActorShadow_Disable(actor->base.shadow);
    if (frame > axe->relocationDelay) {
        Axe_PickRelocationPoint(actor, &actor->base.body.position, &gPlayers[0]->position,
                                         0x40000);
        SceneActorChase_SetControl(actor, Axe_UpdateReappear, 0x25);
    }
}

static inline void clearFlags16(u16 *p, u32 mask)
{
    *p &= ~mask;
}

void Axe_UpdateReappear(struct ChaseActor *actor)
{
    struct Axe *axe = actor->base.context;
    if (SceneActorReaction_TakePrepared(actor)) {
        ActorPhase_GetDrawable(actor)->flags = (ActorPhase_GetDrawable(actor)->flags | 2) & ~1;
        ActorPhase_GetDrawable(actor)->angle = 0;
        ContactCollider_ClearFlags(&actor->base.colliderB, CONTACT_COLLIDER_DISABLED);
        ContactCollider_ClearFlags(&actor->base.colliderA, CONTACT_COLLIDER_DISABLED);
        Sound_PlaySong(0x16c);
    }
    if ((s8)ActorPhase_GetDrawable(actor)->scaleY > 112) {
        ActorPhase_GetDrawable(actor)->scaleY -= 8;
    } else if ((s8)ActorPhase_GetDrawable(actor)->scaleY > 64) {
        ActorPhase_GetDrawable(actor)->scaleX += 2;
        ActorPhase_GetDrawable(actor)->scaleY -= 4;
        ActorShadow_Enable(actor->base.shadow);
    } else if ((s8)ActorPhase_GetDrawable(actor)->scaleX <= 63) {
        ActorPhase_GetDrawable(actor)->scaleX += 4;
    } else {
        ActorPhase_GetDrawable(actor)->scaleX = 64;
        ActorPhase_GetDrawable(actor)->scaleY = 64;
        clearFlags(&axe->flags, AXE_FLAG_VANISHING | AXE_FLAG_HIDDEN);
        actor->base.stepDone = 1;
        clearFlags16(&actor->base.placementFlags, 0x1800);
    }
}
