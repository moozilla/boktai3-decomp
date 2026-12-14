#ifndef GUARD_AREA_EFFECT_H
#define GUARD_AREA_EFFECT_H
#include "system/game_state/game_state.h"
#include "engine/engine_globals.h"
#include "engine/task.h"
#include "player/player.h"
#include "engine/video/sprite.h"
/* Tentative identity: scripted rectangular areas with optional display sprites. */
struct AreaEffectEntry {
    struct ContactPosition position;
    /* the area's marker sprite (AreaEffect_InitializeEntry: priority 3, frame = kind, drawn
     * at position); sprite.flags bit 0 hides it */
    struct DisplaySequenceSprite sprite;
    u8 unknown34[0x2C];
    u8 graphics[2][0x1C];
    u16 tag;
    u8 enabled, unknown9B;
    u8 kind, hasSprite;
    u16 cachedValue;
    u16 xMin, zMin, xMax, zMax;
};
struct AreaEffectManager {
    struct Task task;
    struct Player *player;
    u16 unknown1C, resourceFraction, idleFrame, actionFrame, graphicsId;
    u8 count, mode, visible, override, unknown2A[2];
    struct AreaEffectEntry entries[16];
    u16 resourceFractions[4];
};
/* 0x0200010C */
extern struct AreaEffectManager *gAreaEffectManager;
void AreaEffect_SetBounds(struct AreaEffectEntry *, s32, struct ContactPosition *, s32);
void AreaEffect_AccumulatePlayerResource(struct AreaEffectManager *, s32);
#endif
