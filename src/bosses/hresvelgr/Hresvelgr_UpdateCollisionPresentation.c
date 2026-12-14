#include "global.h"
#include "player/slots.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/math/scene_vec_polar.h"

// confidence=low: synchronizes collision, shadow and camera presentation.

void SceneActors_UpdateEffects(void *);
void Collider_SetPosition(void *, void *, s32);
void Collider_Refresh(void *);
void ScaledShadow_Disable(void *);
void ScaledShadow_Enable(void *);
void Sound_PauseChannel12(s32);
void Hresvelgr_UpdateCameraOffset(void *);
void Camera_SetOffset(s32, void *);
void Camera_ResetOffset(s32);
static inline u32 test(u32 *actor, u32 mask)
{
    return *actor & mask;
}
static inline void SetSpriteVisibility(struct AnimSprite *sprite, s32 hidden)
{
    if (hidden)
        sprite->flags |= 1;
    else
        sprite->flags &= ~1;
}
static inline void RestorePalette(struct HresvelgrTravelActor *actor, u16 bank)
{
    actor->animation.paletteBank = bank;
    actor->animation.palette = actor->normalPalette[0];
}
void Hresvelgr_UpdateCollisionPresentation(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *p2 = actor;
    struct ContactCollider *collider;
    s32 i;
    u32 *flags;
    u32 *resetB, *resetA;
    u16 invuln;
    u32 mask;
    SceneActors_UpdateEffects(actor);
    if (actor->invulnerabilityTimer) {
        u32 mask = 4;
        actor->base.actionFlags |= mask;
        actor->invulnerabilityTimer--;
    }
    invuln = actor->recoveryFrames;
    flags = &actor->base.actionFlags;
    if (invuln) {
        actor->recoveryFrames--;
        if ((actor->recoveryFrames >> 2) & 1) {
            u32 mask = 16;
            *flags |= mask;
        }
        mask = 4;
        *flags |= 4;
    }
    collider = actor->bodyColliders;
    if (test(flags, 4)) {
        actor->lowerBodyHitDamage = 0;
        actor->bodyHitDamage = 0;
        resetA = &p2->base.hitStatRewardFlags;
        resetB = &p2->base.hitReactionFlags;
        for (i = 0; i < 2; i++) {
            collider->flags |= 4;
            collider->flags = (s16)collider->flags & ~8;
            collider++;
        }
    } else {
        collider->offset = actor->bodyOffset;
        resetA = &p2->base.hitStatRewardFlags;
        resetB = &p2->base.hitReactionFlags;
        for (i = 0; i < 2; i++) {
            {
                s32 mask = ~4;
                collider->flags = (collider->flags & mask) | 8;
            }
            Collider_SetPosition(collider, &actor->animation.position, 0);
            collider->direction = actor->side << 6;
            collider++;
        }
    }
    collider = &actor->attackCollider;
    if (!test(flags, 8)) {
        Collider_SetPosition(collider, &actor->animation.position, 0);
        Collider_Refresh(collider);
    }
    if (test(flags, 0x1010000))
        actor->animation.attribute1A = 3;
    else if (*flags & 0x8000000)
        actor->animation.attribute1A = 1;
    else
        actor->animation.attribute1A = 2;
    if (test(flags, 16)) {
        SetSpriteVisibility(&actor->animation, 1);
        mask = 0x10000;
        *flags |= 0x10000;
    } else
        SetSpriteVisibility(&actor->animation, 0);
    if (test(flags, 0x10000))
        ScaledShadow_Disable(actor->scaledShadow);
    else
        ScaledShadow_Enable(actor->scaledShadow);
    if (test(flags, 0x2000000)) {
        gPlayerBackgroundState = actor->backgroundState;
        gPlayerBackgroundMode = p2->base.animationFacing4 <= 1 ? 0 : 64;
    } else {
        gPlayerBackgroundState = 0;
        Sound_PauseChannel12(15);
    }
    if (actor->paletteRestoreTimer > 0) {
        actor->paletteRestoreTimer--;
        if (!actor->paletteRestoreTimer) {
            RestorePalette(actor, 0x2F0);
        }
    }
    if (test(flags, 0x200000)) {
        u32 cameraMask = 4;
        if (gPlayerSlotStatus[0] & cameraMask)
            goto defaultCamera;
        if (!(p2->base.stepFlags & cameraMask)) {
            Hresvelgr_UpdateCameraOffset(actor);
            goto cameraDone;
        }
        Camera_SetOffset(8, &p2->base.body.position);
    } else {
    defaultCamera:
        if (test(flags, 2)) {
            Camera_SetOffset(8, &p2->base.body.position);
        } else {
            actor->cameraState = 0;
            Camera_ResetOffset(8);
        }
    }
cameraDone:
    if (test(flags, 0x400000)) {
        s32 scale = SceneVec_TruncateComponent(gSineTable[(u8)p2->base.effectTimer] << 7) + 64;
        actor->animation.position.y += (actor->verticalSway * scale) / 16;
        if (actor->verticalSway <= 15)
            actor->verticalSway++;
    } else if (actor->verticalSway) {
        s32 scale = SceneVec_TruncateComponent(gSineTable[(u8)p2->base.effectTimer] << 7) + 64;
        actor->animation.position.y += (actor->verticalSway * scale) / 16;
        actor->verticalSway--;
    }
    *resetA = 0;
    *resetB = 0;
}
