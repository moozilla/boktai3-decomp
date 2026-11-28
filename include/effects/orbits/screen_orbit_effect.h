#ifndef GUARD_SCREEN_ORBIT_EFFECT_H
#define GUARD_SCREEN_ORBIT_EFFECT_H

#include "global.h"
#include "engine/task.h"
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

#endif
