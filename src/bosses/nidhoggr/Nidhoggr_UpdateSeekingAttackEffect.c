#include "bosses/nidhoggr/nidhoggr_effect_pool.h"
#include "bosses/nidhoggr/effect_delta_layout.h"
#include "system/game_state/game_state.h"
#include "engine/ram.h"

extern const u16 gUnk_086141BC[];
extern const s16 gUnk_086149C4[];
s32 Callback_InvokeActor(void *, void *);
s32 Math_Atan2(s32, s32);
void Nidhoggr_CreateTimedPositionEffect(struct ContactPosition *, void *);

static inline void StepSequence(struct NidhoggrOwnedEffect *slot)
{
    PlayerCue_StepSequence(&slot->sprite, &slot->sequence);
}

static inline s32 RandomValue(void)
{
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    return gUnk_086141BC[gEffectRandomTableIndex];
}

static inline void AddPosition(struct ContactPosition *out, struct ContactPosition *position)
{
    out->x += position->x;
    out->y += position->y;
    out->z += position->z;
}

// Tentative: an owned Nidhoggr effect that seeks the player before impact.
void Nidhoggr_UpdateSeekingAttackEffect(struct NidhoggrOwnedEffect *owner)
{
    struct EffectDelta delta;
    s32 dx, dy, dz, angle;

    StepSequence(owner);
    switch (owner->state) {
        case 0:
            if ((s16)++owner->motion.x > 8)
                owner->motion.x = 8;
            if (owner->age > 30) {
                owner->state++;
                owner->age = 0;
            }
            return;
        case 255: {
            struct EffectDelta impact;
            void *boss = owner->owner;

            impact.x = 0;
            impact.y = -96;
            impact.z = 0;
            AddPosition((struct ContactPosition *)&impact, &owner->sprite.position);
            Nidhoggr_CreateTimedPositionEffect((struct ContactPosition *)&impact, boss);
            owner->update = 0;
            if (owner->onComplete) {
                Callback_InvokeActor(owner, owner->onComplete);
                owner->onComplete = 0;
            }
            return;
        }
    }
    dx = gGameState->positionX - (s16)owner->sprite.position.x;
    dy = gGameState->positionY - (s16)owner->sprite.position.y;
    dz = gGameState->positionZ - (s16)owner->sprite.position.z;
    angle = Math_Atan2(dx, dz);
    if (RandomValue() <= 0xdfff) {
        delta.x = gUnk_086149C4[(angle + 64) & 255] >> 10;
        delta.y = 0;
        delta.z = gUnk_086149C4[angle & 255] >> 10;
    } else {
        delta.x = gUnk_086149C4[(angle + 64) & 255] >> 9;
        delta.y = 0;
        delta.z = gUnk_086149C4[angle & 255] >> 9;
    }
    angle = 255 & RandomValue();
    delta.x += gUnk_086149C4[(angle + 64) & 255] >> 10;
    delta.z += gUnk_086149C4[angle & 255] >> 10;
    owner->motion = *(struct ContactPosition *)&delta;
    if (owner->age == 0)
        owner->state++;
    if (owner->state > 1 && owner->age > 88) {
        struct EffectDelta impact;
        void *boss = owner->owner;

        impact.x = 0;
        impact.y = -128;
        impact.z = 0;
        AddPosition((struct ContactPosition *)&impact, &owner->sprite.position);
        Nidhoggr_CreateTimedPositionEffect((struct ContactPosition *)&impact, boss);
        Collider_Remove(&owner->bodyCollider);
        owner->update = 0;
        if (owner->onComplete) {
            Callback_InvokeActor(owner, owner->onComplete);
            owner->onComplete = 0;
        }
    } else {
        dx += 48;
        dy += 256;
        dz += 48;
        if ((u32)dx <= 96 && dy >= 0 && dy <= 256 && dz >= 0 && dz <= 96)
            owner->state = 255;
    }
}
