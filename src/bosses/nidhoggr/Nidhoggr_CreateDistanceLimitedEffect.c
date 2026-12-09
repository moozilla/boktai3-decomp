#include "bosses/nidhoggr/nidhoggr_animation.h"
#include "engine/ram.h"

extern const u16 gEffectRandomSamples[];
static const struct ContactPosition sNidhoggrDistanceEffectColliderBounds = {96, 96, 96};
static const struct ContactPosition sNidhoggrDistanceEffectColliderOffset = {0};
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
    u8 zero;
    u32 random;
    u32 attack;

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
    zero = 0;

    sprite->frame = 0;
    effect->state = 0;
    effect->age = zero;
    position = &effect->sprite.position;
    position->x = anchor->x + offset->x;
    position->y = anchor->y + offset->y;
    position->z = anchor->z + offset->z;
    effect->anchor = NULL;
    effect->motion.x = 0x26;
    effect->motion.y = 0;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3ff;
    random = gEffectRandomSamples[gEffectRandomTableIndex];

    effect->motion.z = (random & 7) - 3;
    effect->referenceCoordinate = position->x;
    attack = boss->attackPower >> 3;

    collider = &effect->attackCollider;
    collider->bounds = sNidhoggrDistanceEffectColliderBounds;
    collider->offset = sNidhoggrDistanceEffectColliderOffset;
    ContactCollider_ClearFlags(collider, 4);
    Collider_SetAttackProperties(collider, attack, 0, 0x1000, 0x8000, 4);
    Collider_SetCallback(collider, 0, 0);
    Nidhoggr_DisablePartCollider(&effect->bodyCollider);
    Collider_Refresh(&effect->bodyCollider);
}
