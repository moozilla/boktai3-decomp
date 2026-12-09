#include "bosses/nidhoggr/nidhoggr_animation.h"
#include "player/player_slot_status.h"
#include "engine/engine_pause.h"

extern const struct ContactPosition gNidhoggrSeekingAttackColliderBounds,
    gNidhoggrSeekingBodyColliderBounds;
/* The reader sees these through non-const declarations, as in the ROM: with const ones
 * agbcc reuses the loaded words across its calls. The const definitions after it draw
 * agbcc's "const declaration follows non-const" warning; a conforming compiler rejects
 * the pair, so UBFIX declares them const. */
#ifdef UBFIX
extern const struct ContactPosition gNidhoggrSeekingColliderOffset;
#else
extern struct ContactPosition gNidhoggrSeekingColliderOffset;
#endif
struct NidhoggrOwnedEffect *SceneEffectPool_AllocateSlot(struct NidhoggrEffectPool *);
void SceneEffect_ResetState(struct NidhoggrOwnedEffect *);
void Nidhoggr_UpdateSeekingAttackEffect(void *);
void Nidhoggr_DestroyShadowedEffect(void *);
void Nidhoggr_OnEffectCollision(void *);
void SceneAnimation_OnEffectContact(void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void ScaledShadow_InitializeDefaultSmall(void *, void *);

void Nidhoggr_CreateSeekingAttackEffect(struct NidhoggrEffectPool *pool,
                                        struct ContactPosition *anchor,
                                        struct ContactPosition *offset, struct Nidhoggr *boss)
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
    effect = SceneEffectPool_AllocateSlot(pool);
    if (!effect)
        return;
    SceneEffect_ResetState(effect);
    {
        void (*update)(void *) = Nidhoggr_UpdateSeekingAttackEffect;
        void (*destroy)(void *) = Nidhoggr_DestroyShadowedEffect;

        effect->update = update;
        effect->onComplete = destroy;
    }
    AnimData_Load(effect->animationData, 0xc7ed);
    AnimData_SelectPaletteBank(effect->animationData, 0x1a6);
    Sprite_Init(&effect->sprite, effect->animationData, 0);
    Anim_RestartSequence(&effect->sequence, pool->sequenceResource, 0, 0, 0);
    position = &effect->sprite.position;
    position->x = anchor->x + offset->x;
    position->y = anchor->y + offset->y;
    position->z = anchor->z + offset->z;
    effect->owner = (struct NidhoggrEffect *)boss;
    attack = &effect->attackCollider;
    attack->bounds = gNidhoggrSeekingAttackColliderBounds;
    attack->offset = gNidhoggrSeekingColliderOffset;
    attackFlag = 4;

    attack->flags |= 4;
    Collider_SetAttackProperties(attack, 0, 0, 0, 0, 0);
    Collider_SetCallback(attack, Nidhoggr_OnEffectCollision, effect);
    body = &effect->bodyCollider;
    body->bounds = gNidhoggrSeekingBodyColliderBounds;
    body->offset = gNidhoggrSeekingColliderOffset;
    body->flags &= ~attackFlag;
    bodyFlags = 0x1008;

    body->flags |= bodyFlags;
    Collider_SetBodyProperties(body, 1, 0x120, 16);
    Collider_SetCallback(body, SceneAnimation_OnEffectContact, effect);
    Collider_Refresh(body);
    ScaledShadow_InitializeDefaultSmall(effect->shadow, position);
    Sound_PlaySongChecked(0x1b9);
}

/* Defined after their reader (see the declarations above). */
const struct ContactPosition gNidhoggrSeekingBodyColliderBounds = {96, 128, 96};
const struct ContactPosition gNidhoggrSeekingAttackColliderBounds = {48, 128, 48};
const struct ContactPosition gNidhoggrSeekingColliderOffset = {0, -128, 0};
