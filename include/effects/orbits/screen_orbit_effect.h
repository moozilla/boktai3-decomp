#ifndef GUARD_SCREEN_ORBIT_EFFECT_H
#define GUARD_SCREEN_ORBIT_EFFECT_H

#include "global.h"
#include "engine/engine.h"
#include "engine/math/math_shift.h"
#include "engine/task.h"
#include "engine/video/render.h"
#include "engine/video/sprite_oam.h"

/* confidence=low: one screen icon per link player, circling the screen center on the side of
 * the player's position. */
struct ScreenOrbitSlot {
    u8 state; /* index into the update callback table */
    u8 angle;
    u8 entered;
    u8 unk_03;
    u32 age;
    struct SpriteDrawable sprite;
    struct ContactPosition world;
};

struct ScreenOrbitEffect {
    struct Task task;
    struct ContactPosition center;
    struct ScreenOrbitSlot slots[4];
    void *resource;
};

typedef char ScreenOrbitSlotSizeCheck[sizeof(struct ScreenOrbitSlot) == 0x38 ? 1 : -1];
typedef char ScreenOrbitEffectSizeCheck[sizeof(struct ScreenOrbitEffect) == 0x104 ? 1 : -1];

void ScreenOrbitEffect_InitSlot(struct ScreenOrbitEffect *, struct ScreenOrbitSlot *);
void ScreenOrbitEffect_DestroySlot(struct ScreenOrbitEffect *, struct ScreenOrbitSlot *);
s32 ScreenOrbitEffect_Init(struct ScreenOrbitEffect *);
u32 ScreenOrbitEffect_Destroy(struct ScreenOrbitEffect *);
s32 EffectQuad_UpdateEntries(struct ScreenOrbitEffect *);

/* Projects a world position to the screen. */
static inline void Project(struct ContactPosition *out, const struct ContactPosition *world)
{
    s32 x = world->x;
    s32 z = world->z;
    s32 depth, height, y, sum;

    out->x = Math_ShiftTowardZero((x - z) * 3, 5);
    sum = Math_ShiftTowardZero((x + z) * 3, 5);
    depth = sum;
    height = Math_ShiftTowardZero(world->y * 3, 5);
    y = depth - height;
    depth += height;
    out->x = out->x - (*(struct ContactPosition *)gCameraOrigin).x + 120;
    out->y = y - (*(struct ContactPosition *)gCameraOrigin).y + 80;
    depth -= (u16)(*(struct ContactPosition *)gCameraOrigin).z;
    out->z = depth;
}

static inline u32 DistanceSquared(const struct ContactPosition *a, const struct ContactPosition *b)
{
    s32 dx = a->x - b->x;
    s32 dz = a->z - b->z;

    return dx * dx + dz * dz;
}

/* Shows the icon 50 pixels from the screen center, toward the player's position. */
static inline void PlaceOnRing(struct ScreenOrbitSlot *slot)
{
    slot->sprite.flags &= ~1;
    slot->sprite.position.x =
        Math_ShiftTowardZero(gUnk_086149C4[(slot->angle + 64) & 255] * 50, 12) + 120;
    slot->sprite.position.y = Math_ShiftTowardZero(gUnk_086149C4[slot->angle] * 50, 12) + 80;
    slot->sprite.position.z = 0;
    slot->sprite.angle = 160 - slot->angle;
}

#endif
