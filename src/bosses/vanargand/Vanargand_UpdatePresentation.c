#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/video/render.h"
#include "bosses/vanargand/vanargand_stage_colors.h"
#include "engine/input.h"
#include "engine/engine_globals.h"
#include "scene/collision/contact_position.h"

// confidence=low: applies camera, collision, palette and shake presentation effects.
#include "engine/ram.h"
extern s16 gSineTable[];
void SceneActors_UpdateEffects(void *);
void Camera_BlendOffset(void *, void *, s32);
void Camera_SetOffset(s32, void *);
void Camera_RequestShake(s32);
void Collider_SetPosition(void *, void *, s32);
void Collider_Refresh(void *);
void Vanargand_UpdatePaletteTransition(void *);
s32 ScalarApproach_StepSixteenth(s32, s32);
void ScreenPalette_UpdateState(void *);

static inline s32 Scale(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -(-value >> 12);
}
static inline void Direction(struct ContactPosition *v, s32 angle, s32 length)
{
    v->x = Scale(gSineTable[(angle + 64) & 255] * length);
    v->y = 0;
    v->z = Scale(gSineTable[angle] * length);
}
static inline s32 RandomValue(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(u16 *)((gRandomIndex << 1) + RANDOM_TABLE_ADDR);
}

static inline void ClearColliderFlag(u32 mask, struct ContactCollider *c)
{
    c->flags &= ~mask;
}
static inline void SetAnimationFlag(struct AnimSprite *a)
{
    a->flags |= 1;
}
static inline void ClearAnimationFlag(struct AnimSprite *a)
{
    a->flags &= ~1;
}
static inline void ClearActorFlag(u32 mask, struct VanargandPairAttack *p)
{
    p->base.actionFlags &= ~mask;
}
void Vanargand_UpdatePresentation(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    struct ContactCollider *health;

    SceneActors_UpdateEffects(p);
    if (gPadState[0].held & B_BUTTON) {
        if (gPadState[0].pressed & DPAD_UP) {
            if (p->debugValue > 1)
                p->debugValue--;
        } else if (gPadState[0].pressed & DPAD_DOWN) {
            p->debugValue++;
        }
    }
    if (VanargandPairAttack_TestFlags(self, VANARGAND_FLAG_CAMERA_CUE)) {
        switch (p->pendingCue) {
            case 3:
                Camera_SetOffset(8, &self->base.body.position);
                break;

            case 1:
                Camera_BlendOffset(self->base.playerPositions[0], &p->head.position, 128);
                break;

            case 2:
                if (p->selectedHalf & 1)
                    Camera_BlendOffset(self->base.playerPositions[0], &p->pair->halves[0].sprite.position, 128);
                else if (p->selectedHalf & 2)
                    Camera_BlendOffset(self->base.playerPositions[0], &p->pair->halves[1].sprite.position, 128);
                break;

            case 4:
                Camera_SetOffset(8, &p->part.sprite.position);
                break;

            case 0:

            default:
                Camera_BlendOffset(self->base.playerPositions[0], &p->part.sprite.position, 128);
                break;
        }
    }
    if (p->flash) {
        Camera_RequestShake(p->flash);
        p->flash--;
    }
    if (p->hitDuration > 0) {
        u32 mask = 4;
        self->base.actionFlags |= mask;
        p->hitDuration--;
    }
    if (VanargandPairAttack_TestFlags(self, VANARGAND_FLAG_HIDE_HEAD)) {
        SetAnimationFlag(&p->head.animation);
        ClearActorFlag(0x80000, self);
    } else {
        ClearAnimationFlag(&p->head.animation);
    }
    if (VanargandPairAttack_TestFlags(self, VANARGAND_FLAG_SHOW_CHARGE))
        p->head.chargeSprite.sprite.flags &= ~1;
    else
        p->head.chargeSprite.sprite.flags |= 1;
    if (p->impactShake) {
        Camera_RequestShake(12);
        p->impactShake--;
    }
    health = &p->damageSource;
    if (VanargandPairAttack_TestFlags(self, VANARGAND_FLAG_INVULNERABLE)) {
        p->damage = 0;
        health->flags |= 4;
    } else {
        ClearColliderFlag(4, health);
        Collider_SetPosition(health, &p->head.animation.position, 0);
    }
    health = &p->attackCollider;
    if (!VanargandPairAttack_TestFlags(self, VANARGAND_FLAG_COLLIDERS_PARKED)) {
        s32 i;
        Collider_SetPosition(health, &self->base.body.position, 0);
        Collider_Refresh(health);
        for (i = 0; i < 2; i++) {
            Collider_SetPosition(&p->radialColliders[i], &p->backdrop.position, 0);
            Collider_Refresh(&p->radialColliders[i]);
        }
    }
    if (p->flashTimer > 0) {
        if ((--p->flashTimer) == 0) {
            s32 kind = 0x6F;
            if (!p->variant)
                kind = 0x7F;
            switch (kind) {
                case 0x6F: {
                    CpuSet(gPaletteBankData + 0xDE0, p->palettes, 0x4000020);
                    CpuSet(p->fadeA, gBgPaletteBuffer, 0x4000068);
                    Vanargand_SetStageColors(p->stage);
                    break;
                }

                case 0x82:
                    CpuSet(gPaletteBankData + 0x1040, p->palettes, 0x4000020);
                    CpuSet(p->fadeB, gBgPaletteBuffer, 0x4000068);
                    break;

                case 0x7F:
                    CpuSet(gPaletteBankData + 0xFE0, p->palettes, 0x4000018);
                    CpuSet(p->fadeC, gBgPaletteBuffer, 0x4000068);
                    break;

                default:
                    CpuSet(gPaletteBankData + 0x3240, p->palettes, 0x4000008);
                    break;
            }

            Vanargand_ResetPaletteTransition(p);
        }
    } else if (p->paletteMode) {
        Vanargand_UpdatePaletteTransition(p);
    }
    if (p->delay > 0) {
        u32 angle = RandomValue();
        s32 product = gSineTable[(angle + 64) & 255] * (p->delay << 3);
        p->head.animation.position.x += Scale(product);
        p->head.animation.position.z += Scale(gSineTable[angle & 255] * (p->delay << 3));
        p->delay--;
    }
    if (p->lowered == 1)
        p->part.flags |= 1;
    if (VanargandPairAttack_TestFlags(self, VANARGAND_FLAG_CIRCLE_PLAYER)) {
        struct ContactPosition destination;
        Direction(&destination, self->base.playerBearings[0], 128);
        destination.x += 1024;
        destination.y += 256;
        destination.z += 1024;
        self->base.body.position.x = ScalarApproach_StepSixteenth(self->base.body.position.x, destination.x);
        self->base.body.position.z = ScalarApproach_StepSixteenth(self->base.body.position.z, destination.z);
    }
    ScreenPalette_UpdateState(&p->head.backdropFade);
}
