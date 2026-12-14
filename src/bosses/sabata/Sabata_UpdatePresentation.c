#include "bosses/sabata/sabata.h"
#include "engine/word_flags.h"

static inline void fade(struct AnimSprite *a)
{
    a->flags = (a->flags & ~1) | 0x200;
}
static inline void unfade(struct AnimSprite *a)
{
    a->flags &= ~0x201;
}
void SceneActors_UpdateEffects(void *);
void SceneActors_UpdateConvergingParticles(void *);
u32 ActorExtension_ResetState(void *);
void Collider_SetPosition(void *, void *, u32);
void SpriteComponent_Resume(void *);
void SpriteComponent_Suspend(void *);
void ProximityVolume_DispatchUpdate(void *);
s32 SabataPosition_SaveSelectedPoint(void *);
void SabataFrost_StartEmission(void *, void *);
void SabataFrost_StopEmission(void *);
void ActorShadow_Disable(void *);
void ActorShadow_Enable(void *);
void Camera_RequestShake(s32);
s32 ActorProperty_GetConstant34(void *);
void Camera_SetOffset(s32, void *);
void SceneActors_EmitRandomBursts(void *);
void Sabata_UpdateSequencePalette(void *);

void Sabata_UpdatePresentation(struct Sabata *p)
{
    struct Sabata *q = p;
    struct SceneActorBody *sprite = &p->base.body;
    u32 *flags;
    struct ContactCollider *collider;
    u8 *grounded;
    u32 v;
    u32 val;
    SceneActors_UpdateEffects(p);
    SceneActors_UpdateConvergingParticles(p);
    if (p->base.actionState == 10) {
        if (q->base.effectParameter > 0)
            q->base.effectParameter--;
    } else
        q->base.effectParameter = 0;
    v = q->contactHoldoff;
    flags = &p->base.actionFlags;
    if (v) {
        WordFlags_Set(4, flags);
        q->contactHoldoff--;
    }
    collider = &q->bodyCollider;
    if (WordFlags_Test(flags, 4)) {
        collider->flags |= 4;
        ActorExtension_ResetState(q);
    } else {
        ContactCollider_ClearFlags(collider, 6);
        Collider_SetPosition(collider, &q->graphics.position, 0);
        q->bodyCollider.direction = sprite->direction;
    }
    collider = &q->proximityCollider;
    if (WordFlags_Test(flags, 0x400000)) {
        collider->flags |= 4;
    } else {
        ContactCollider_ClearFlags(collider, 4);
        Collider_SetPosition(collider, &q->graphics.position, 0);
        q->proximityCollider.direction = sprite->direction;
    }
    if (WordFlags_Test(flags, 0x100000))
        SpriteComponent_Resume(q->spinEffect);
    else
        SpriteComponent_Suspend(q->spinEffect);
    ProximityVolume_DispatchUpdate(q->proximityVolume);
    q->playerSeen = SabataPosition_SaveSelectedPoint(q);
    if (WordFlags_Test(flags, 0x200000))
        SabataFrost_StartEmission(q->frostEmitter, &p->base.body.position);
    else
        SabataFrost_StopEmission(q->frostEmitter);
    if (WordFlags_Test(flags, 0x10)) {
        AnimSprite_Hide(&q->graphics);
        ActorShadow_Disable(q->shadow);
        CameraTracking_ClearRequests(&q->camera, 1);
        ContactCollider_ClearFlags(&q->bodyCollider, 8);
        grounded = &p->base.locked;
    } else if (*flags & 0x40000) {
        fade(&q->graphics);
        ActorShadow_Disable(q->shadow);
        CameraTracking_ClearRequests(&q->camera, 1);
        ContactCollider_ClearFlags(&q->bodyCollider, 8);
        grounded = &p->base.locked;
    } else {
        unfade(&q->graphics);
        val = p->base.locked;
        grounded = &p->base.locked;
        // concession-ok(duplicate-branches): the ROM keeps the special test (cmp/beq at 0817FBBC) and both arms, so the original had separate arms for a special and a normal landing that came to the same calls
        if (val) {
            ActorShadow_Enable(q->shadow);
            CameraTracking_ClearRequests(&q->camera, 1);
        } else {
            ActorShadow_Enable(q->shadow);
            CameraTracking_ClearRequests(&q->camera, 1);
        }
        if (WordFlags_Test(flags, 0x20)) {
            struct ContactCollider *body = &q->bodyCollider;
            body->flags |= 8;
        } else
            ContactCollider_ClearFlags(&q->bodyCollider, 8);
    }
    if (q->cameraShakeFrames) {
        Camera_RequestShake((q->cameraShakeFrames * q->cameraShakeFrames) >> 2);
        q->cameraShakeFrames--;
    }
    if (q->shakeStrength) {
        q->shakeStrength--;
        WordFlags_Set(0x20000, flags);
    }
    if (q->paletteRestoreTimer > 0) {
        q->paletteRestoreTimer--;
        if (q->paletteRestoreTimer <= 0) {
            s32 k = ActorProperty_GetConstant34(q);
            if (k == 0)
                q->graphics.palette = q->hitPalette;
            else if (k == 1)
                q->graphics.palette = q->lightHitPalette;
            else if (k == 2)
                q->graphics.palette = q->blendPalette;
            else
                q->graphics.palette = q->normalPalette;
            q->paletteRestoreTimer = 0;
        }
    } else if (q->paletteMode)
        Sabata_UpdateSequencePalette(q);
    if (!*grounded) {
        if (p->base.actionState == 0xb)
            Camera_SetOffset(0xf, &q->graphics.position);
        else
            CameraTracking_Update(&q->camera);
    } else
        Camera_SetOffset(0x1e, &q->graphics.position);
    if (*grounded && q->emitBursts && !(p->base.effectTimer & 0xf))
        SceneActors_EmitRandomBursts(q);
    p->base.hitStatRewardFlags = 0;
    p->base.hitReactionFlags = 0;
    p->base.effectTimer++;
}
