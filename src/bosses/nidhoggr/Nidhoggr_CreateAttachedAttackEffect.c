#include "bosses/nidhoggr/nidhoggr_animation.h"
#include "player/player_slot_status.h"
#include "engine/engine_pause.h"

static const struct ContactPosition sNidhoggrAttachedAttackColliderBounds = {128, 32, 32};
static const struct ContactPosition sNidhoggrAttachedAttackColliderOffset = {0};
struct NidhoggrOwnedEffect *SceneEffectPool_AllocateSlot(struct NidhoggrEffectPool *);
void SceneEffect_ResetState(struct NidhoggrOwnedEffect *);
void Nidhoggr_UpdateDetachedAttackEffect(void *);
void Nidhoggr_DestroyCollidableEffect(void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void Nidhoggr_CreateAttachedAttackEffect(struct NidhoggrEffectPool *pool,
                                         struct ContactPosition *anchor,
                                         struct ContactPosition *offset, struct Nidhoggr *boss)
{
    struct NidhoggrOwnedEffect *effect;
    struct ContactPosition *position;
    struct ContactCollider *collider;
    u16 attack;

    if (Engine_PauseBits(0x400))
        return;
    if (PlayerSlot_ReadStatus(0, 4))
        return;
    effect = SceneEffectPool_AllocateSlot(pool);
    if (!effect)
        return;
    SceneEffect_ResetState(effect);
    {
        void (*update)(void *) = Nidhoggr_UpdateDetachedAttackEffect;
        void (*destroy)(void *) = Nidhoggr_DestroyCollidableEffect;

        effect->update = update;
        effect->onComplete = destroy;
    }
    AnimData_Load(effect->animationData, 0xc7ed);
    AnimData_SelectPaletteBank(effect->animationData, 0x1a9);
    Sprite_Init(&effect->sprite, effect->animationData, 0);
    Anim_RestartSequence(&effect->sequence, pool->sequenceResource, 2, 0, 8);
    effect->anchor = anchor;
    effect->motion = *offset;
    position = &effect->sprite.position;
    position->x = anchor->x + offset->x;
    position->y = anchor->y + offset->y;
    position->z = anchor->z + offset->z;
    attack = boss->attackPower;
    collider = &effect->attackCollider;
    collider->bounds = sNidhoggrAttachedAttackColliderBounds;
    collider->offset = sNidhoggrAttachedAttackColliderOffset;
    collider->flags |= 4;
    Collider_SetAttackProperties(collider, attack, 5, 0x10, 0x40020, 0x1e);
    Collider_SetCallback(collider, 0, 0);
    Nidhoggr_DisablePartCollider(&effect->bodyCollider);
    Collider_Refresh(&effect->bodyCollider);
    Sound_PlaySongChecked(0x1b6);
}
