#include "bosses/nidhoggr/nidhoggr_animation.h"
#include "player/player_slot_status.h"
#include "engine/engine_pause.h"

static const struct ContactPosition sNidhoggrFallingAttackColliderBounds = {48, 48, 48};
static const struct ContactPosition sNidhoggrFallingBodyColliderBounds = {96, 128, 96};
static const struct ContactPosition sNidhoggrFallingBodyColliderOffset = {0, -128};
static const struct ContactPosition sNidhoggrFallingAttackColliderOffset = {0};
struct NidhoggrOwnedEffect *SceneEffectPool_AllocateSlot(struct NidhoggrEffectPool *);
void SceneEffect_ResetState(struct NidhoggrOwnedEffect *);
void Nidhoggr_UpdateFallingAttackEffect(void *);
void Nidhoggr_DestroyShadowedEffect(void *);
void Nidhoggr_OnEffectCollision(void *);
void ScaledShadow_Disable(void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void ScaledShadow_InitializeDefaultSmall(void *, void *);

void Nidhoggr_CreateFallingAttackEffect(struct NidhoggrEffectPool *pool,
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
        void (*update)(void *) = Nidhoggr_UpdateFallingAttackEffect;
        void (*destroy)(void *) = Nidhoggr_DestroyShadowedEffect;

        effect->update = update;
        effect->onComplete = destroy;
    }
    AnimData_Load(effect->animationData, 0xc7ed);
    AnimData_SelectPaletteBank(effect->animationData, 0x1a6);
    Sprite_Init(&effect->sprite, effect->animationData, 0);
    Anim_RestartSequence(&effect->sequence, pool->sequenceResource, 3, 0, 0);
    effect->anchor = anchor;
    effect->motion = *offset;
    position = &effect->sprite.position;
    position->x = anchor->x + offset->x;
    position->y = anchor->y + offset->y;
    position->z = anchor->z + offset->z;
    effect->owner = (struct NidhoggrEffect *)boss;
    attack = &effect->attackCollider;
    attack->bounds = sNidhoggrFallingAttackColliderBounds;
    attack->offset = sNidhoggrFallingAttackColliderOffset;
    attackFlag = 4;

    attack->flags |= 4;
    Collider_SetAttackProperties(attack, 0, 0, 0, 0, 0);
    Collider_SetCallback(attack, Nidhoggr_OnEffectCollision, effect);
    body = &effect->bodyCollider;
    body->bounds = sNidhoggrFallingBodyColliderBounds;
    body->offset = sNidhoggrFallingBodyColliderOffset;
    body->flags &= ~attackFlag;
    bodyFlags = 0x1008;

    body->flags |= bodyFlags;
    Collider_SetBodyProperties(body, 1, 0x120, 16);
    Collider_SetCallback(body, Nidhoggr_OnEffectCollision, effect);
    Collider_Refresh(body);
    Sound_PlaySongChecked(0x1b4);
    ScaledShadow_InitializeDefaultSmall(effect->shadow, position);
    ScaledShadow_Disable(effect->shadow);
}
