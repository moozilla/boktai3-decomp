#include "bosses/nidhoggr/nidhoggr_effect_pool.h"
#include "player/player_slot_status.h"
#include "engine/engine_pause.h"

void NidhoggrEffect_UpdatePool(struct NidhoggrEffectPool *);

void Nidhoggr_ClearEffectPools(struct NidhoggrEffectPool *);

void NidhoggrEffect_InitPool(struct NidhoggrEffectPool *);

void PlayerStats_AddContactHundredths(u32, u32, s32);

void ExplosionEffect_Create(const struct ContactPosition *, s32, u32, u32, u32);

struct NidhoggrOwnedEffect *SceneEffectPool_AllocateSlot(void *);

void SceneEffect_ResetState(void *);

void Nidhoggr_DestroyShadowedEffect(void *);

void Nidhoggr_OnEffectCollision(void *);

void Anim_RestartSequence(void *, void *, u32, u32, u32);

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void Collider_SetBodyProperties(void *, s32, s32, s32);

void ScaledShadow_InitializeDefaultSmall(void *, void *);

void ScaledShadow_Disable(void *);

extern const u16 gEffectRandomSamples[];

extern const struct ContactPosition gNidhoggrOwnedSeekingAttackColliderBounds,
    gNidhoggrOwnedSeekingBodyColliderBounds;

/* The reader sees these through non-const declarations, as in the ROM: with const ones
 * agbcc reuses the loaded words across its calls. The const definitions after it draw
 * agbcc's "const declaration follows non-const" warning; a conforming compiler rejects
 * the pair, so UBFIX declares them const. */
#ifdef UBFIX
extern const struct ContactPosition gNidhoggrOwnedSeekingColliderOffset;
#else
extern struct ContactPosition gNidhoggrOwnedSeekingColliderOffset;
#endif

static inline s32 RandomValue(void)
{
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    return gEffectRandomSamples[gEffectRandomTableIndex];
}

static inline void AddPosition(struct ContactPosition *out, struct ContactPosition *position)
{
    out->x += position->x;
    out->y += position->y;
    out->z += position->z;
}

u32 NidhoggrEffect_UpdateTask(struct NidhoggrEffect *effect)
{
    NidhoggrEffect_UpdatePool(&effect->pool);
    return 0;
}

u32 NidhoggrEffect_DestroyTask(struct NidhoggrEffect *effect)
{
    Nidhoggr_ClearEffectPools(&effect->pool);
    return 0;
}

struct NidhoggrEffect *NidhoggrEffect_Create(u32 impactVariant, u32 contactHundredths)
{
    struct NidhoggrEffect *effect = Task_Create(8, sizeof(*effect));
    if (effect != 0) {
        Task_SetCallbacks(effect, (void (*)(void *))NidhoggrEffect_UpdateTask,
                          (void (*)(void *))NidhoggrEffect_DestroyTask);
        NidhoggrEffect_InitPool(&effect->pool);
        effect->impactVariant = impactVariant;
        effect->contactHundredths = contactHundredths;
    }
    return effect;
}

void NidhoggrEffect_OnContact(u32 first, u32 second, struct NidhoggrOwnedEffect *slot)
{
    struct NidhoggrEffect *owner = slot->owner;
    slot->state = 0xff;
    PlayerStats_AddContactHundredths(first, second, owner->contactHundredths);
}

void NidhoggrEffect_CreatePositionEffect(const struct ContactPosition *position,
                                         struct NidhoggrEffect *effect)
{
    ExplosionEffect_Create(position, 0x10, effect->impactVariant, 0xa, 0);
}

void Nidhoggr_UpdateOwnedSeekingEffect(struct NidhoggrOwnedEffect *owner)
{
    struct NidhoggrEffectDelta delta;
    s32 dx, dy, dz, angle;

    PlayerCue_StepSequence(&owner->sprite, &owner->sequence);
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
            struct NidhoggrEffectDelta impact;
            void *boss = owner->owner;

            impact.x = 0;
            impact.y = -96;
            impact.z = 0;
            AddPosition((struct ContactPosition *)&impact, &owner->sprite.position);
            NidhoggrEffect_CreatePositionEffect((struct ContactPosition *)&impact, boss);
            owner->update = 0;
            if (owner->onComplete) {
                Callback_InvokeActor(owner, owner->onComplete);
                owner->onComplete = 0;
            }
            return;
        }
    }
    dx = gGameState->positionX - owner->sprite.position.x;
    dy = gGameState->positionY - owner->sprite.position.y;
    dz = gGameState->positionZ - owner->sprite.position.z;
    angle = Math_Atan2(dx, dz);
    if (RandomValue() <= 0xdfff) {
        delta.x = gSineTable[(angle + 64) & 255] >> 10;
        delta.y = 0;
        delta.z = gSineTable[angle & 255] >> 10;
    } else {
        delta.x = gSineTable[(angle + 64) & 255] >> 9;
        delta.y = 0;
        delta.z = gSineTable[angle & 255] >> 9;
    }
    angle = 255 & RandomValue();
    delta.x += gSineTable[(angle + 64) & 255] >> 10;
    delta.z += gSineTable[angle & 255] >> 10;
    owner->motion = *(struct ContactPosition *)&delta;
    if (owner->age == 0)
        owner->state++;
    if (owner->state > 1 && owner->age > 88) {
        struct NidhoggrEffectDelta impact;
        void *boss = owner->owner;

        impact.x = 0;
        impact.y = -128;
        impact.z = 0;
        AddPosition((struct ContactPosition *)&impact, &owner->sprite.position);
        NidhoggrEffect_CreatePositionEffect((struct ContactPosition *)&impact, boss);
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

void Nidhoggr_CreateOwnedSeekingEffect(struct NidhoggrEffect *owner, struct ContactPosition *anchor,
                                       struct ContactPosition *offset)
{
    struct NidhoggrOwnedEffect *effect;
    struct ContactPosition *position;
    struct ContactCollider *attack, *body;
    u32 attackFlag;
    u32 bodyFlags;

    if (Engine_PauseBits(0x400))
        return;
    if (PlayerSlot_ReadStatus(0, 4))
        return;
    effect = SceneEffectPool_AllocateSlot(&owner->pool);
    if (!effect)
        return;
    SceneEffect_ResetState(effect);
    {
        void (*update)(void *) = Nidhoggr_UpdateOwnedSeekingEffect;
        void (*destroy)(void *) = Nidhoggr_DestroyShadowedEffect;

        effect->update = update;
        effect->onComplete = destroy;
    }
    AnimData_Load(effect->animationData, 0xc7ed);
    AnimData_SelectPaletteBank(effect->animationData, 0x1a6);
    Sprite_Init(&effect->sprite, effect->animationData, 0);
    Anim_RestartSequence(&effect->sequence, owner->pool.sequenceResource, 0, 0, 0);
    position = &effect->sprite.position;
    position->x = anchor->x + offset->x;
    position->y = anchor->y + offset->y;
    position->z = anchor->z + offset->z;
    effect->owner = owner;
    attack = &effect->attackCollider;
    attack->bounds = gNidhoggrOwnedSeekingAttackColliderBounds;
    attack->offset = gNidhoggrOwnedSeekingColliderOffset;
    attackFlag = 4;

    attack->flags |= 4;
    Collider_SetAttackProperties(attack, 0, 0, 0, 0, 0);
    Collider_SetCallback(attack, Nidhoggr_OnEffectCollision, effect);
    body = &effect->bodyCollider;
    body->bounds = gNidhoggrOwnedSeekingBodyColliderBounds;
    body->offset = gNidhoggrOwnedSeekingColliderOffset;
    body->flags &= ~attackFlag;
    bodyFlags = 0x1008;

    body->flags |= bodyFlags;
    Collider_SetBodyProperties(body, 1, 0x120, 16);
    Collider_SetCallback(body, NidhoggrEffect_OnContact, effect);
    Collider_Refresh(body);
    ScaledShadow_InitializeDefaultSmall(effect->shadow, position);
    Sound_PlaySongChecked(0x1b9);
}

/* Defined after their reader (see the declarations above). */
const struct ContactPosition gNidhoggrOwnedSeekingBodyColliderBounds = {96, 128, 96};
const struct ContactPosition gNidhoggrOwnedSeekingAttackColliderBounds = {48, 128, 48};
const struct ContactPosition gNidhoggrOwnedSeekingColliderOffset = {0, -128, 0};
