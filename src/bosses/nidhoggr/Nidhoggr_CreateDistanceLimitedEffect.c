#include "bosses/nidhoggr/nidhoggr_animation.h"
#include "engine/ram.h"

extern const u16 gUnk_086141BC[];
extern const struct ContactPosition gUnk_0824F29C, gUnk_0824F2A4;
struct NidhoggrOwnedEffect *SceneEffectPool_AllocateSlot(struct NidhoggrEffectPool *);
void SceneEffect_ResetState(struct NidhoggrOwnedEffect *);
void Nidhoggr_UpdateDistanceLimitedEffect(void *);
void Nidhoggr_DestroyCollidableEffect(void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void Nidhoggr_CreateDistanceLimitedEffect(struct NidhoggrEffectPool *pool,
                                          struct ContactPosition *anchor,
                                          struct ContactPosition *offset, struct Nidhoggr *boss)
{
    struct NidhoggrOwnedEffect *effect = SceneEffectPool_AllocateSlot(pool);
    u8 *animation;
    struct ContactPosition *position;
    struct ContactSwarmSprite *sprite;
    struct ContactCollider *collider;

    if (!effect)
        return;
    SceneEffect_ResetState(effect);
    {
        void (*update)(void *) = Nidhoggr_UpdateDistanceLimitedEffect;
        void (*destroy)(void *) = Nidhoggr_DestroyCollidableEffect;

        effect->update = update;
        effect->onComplete = destroy;
    }
    animation = effect->animationData;
    AnimData_Load(animation, 0xa0d5);
    AnimData_SelectPaletteBank(animation, 0x5d);
    sprite = &effect->sprite;
    Sprite_Init(sprite, animation, 0);
    {
        u8 zero = 0;

        sprite->frame = 0;
        effect->state = zero;
        effect->age = zero;
    }
    position = &effect->sprite.position;
    position->x = anchor->x + offset->x;
    position->y = anchor->y + offset->y;
    position->z = anchor->z + offset->z;
    effect->anchor = NULL;
    effect->motion.x = 0x26;
    effect->motion.y = 0;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3ff;
    {
        u32 random = gUnk_086141BC[gEffectRandomTableIndex];

        effect->motion.z = (random & 7) - 3;
    }
    effect->referenceCoordinate = position->x;
    {
        u32 attack = boss->attackPower >> 3;

        collider = &effect->attackCollider;
        collider->bounds = gUnk_0824F29C;
        collider->offset = gUnk_0824F2A4;
        ContactCollider_ClearFlags(collider, 4);
        Collider_SetAttackProperties(collider, attack, 0, 0x1000, 0x8000, 4);
    }
    Collider_SetCallback(collider, 0, 0);
    Nidhoggr_DisablePartCollider(&effect->bodyCollider);
    Collider_Refresh(&effect->bodyCollider);
}
