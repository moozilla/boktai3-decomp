#include "effects/projectiles/timed_sprite.h"
#include "engine/ram.h"
extern const s16 gUnk_086149C4[];
struct TimedSpritePool *DirectionalProjectile_EnsurePool(void);
struct DisplaySequenceSprite *DirectionalProjectile_AllocateSprite(struct TimedSpritePool *);
void TimedSprite_InitCollider(struct TimedSprite *, u32, u32, u32, u32);
void Sprite_Init(void *, void *, u32);
u32 Anim_SetSequence(void *, void *, u32, u32, u32);
static inline void SelectDirection(u8 *angle, u8 *row, u8 *flip)
{
    u32 quadrant = ((*angle + 0x60) >> 6) & 3;
    if (quadrant > 1) {
        *flip = 1;
        *row = 3 - quadrant;
    } else {
        *flip = 0;
        *row = quadrant;
    }
}
static inline s32 Scale(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}
void MovingSprite_Create(struct ContactPosition *position, u32 angle, u32 arg2, u32 arg3, u32 arg4,
                         u32 arg5, s32 speed)
{
    struct TimedSpritePool *pool = (struct TimedSpritePool *)gMovingSpritePool;
    struct TimedSprite *slot;
    struct DisplaySequenceSprite *sprite;
    u8 row, flip;
    if (!pool) {
        pool = DirectionalProjectile_EnsurePool();
        if (!pool)
            return;
    }
    slot = (struct TimedSprite *)DirectionalProjectile_AllocateSprite(pool);
    if (!slot)
        return;
    slot->state = 1;
    slot->age = 0;
    slot->angle = angle;
    slot->blinkAge = 0;
    TimedSprite_InitCollider(slot, arg2, arg3, arg4, arg5);
    sprite = &slot->sprite;
    Sprite_Init(sprite, &pool->graphics, 0);
    SelectDirection(&slot->angle, &row, &flip);
    Anim_SetSequence(&slot->sequence, pool->sequenceData, 0x12, row, flip);
    sprite->position = *position;
    slot->velocity.x = Scale(gUnk_086149C4[(slot->angle + 0x40) & 0xff] * speed);
    slot->velocity.z = Scale(gUnk_086149C4[slot->angle] * speed);
    slot->velocity.y = 10;
    sprite->flags |= 1;
    sprite->priority = 1;
}
