#ifndef GUARD_SOLAR_ROOT_H
#define GUARD_SOLAR_ROOT_H

#include "global.h"
#include "engine/engine.h"
#include "engine/video/sprite.h"
#include "scene/collision/contact_collider.h"
#include "scene/collision/contact_position.h"
#include "scene/scene_animation.h"
#include "scene/terrain/terrain_cell_probe.h"

enum SolarRootState {
    SOLAR_ROOT_STATE_IDLE,
    SOLAR_ROOT_STATE_REVEALED,
    SOLAR_ROOT_STATE_ACTIVE,
    SOLAR_ROOT_STATE_HIDDEN
};

struct SolarRootEntry {
    struct DisplaySequenceSprite sprite;
    struct SceneAnimation animation;  /* 0x2C */
    struct ContactCollider collider;  /* 0x48 */
    u8 body[0x48];                    /* 0x9C: scene actor body, registered when bodyEnabled */
    struct ContactPosition position;   /* 0xE4 */
    u8 unknownEC;
    u8 bodyEnabled;
    u16 collisionId;                  /* 0xEE */
    s16 scriptId;                     /* 0xF0 */
    u16 terrainCell;                  /* 0xF2 */
    u16 stateTimer;                   /* 0xF4 */
    u16 flashIndex;                   /* 0xF6: shared palette to flash */
    u16 hitCount;                     /* 0xF8 */
    u16 hitsRequired;                 /* 0xFA */
    s16 health;                       /* 0xFC */
    u16 maxHealth;                    /* 0xFE */
    u8 flashTimer;                    /* 0x100 */
    u8 unknown101;
    u8 state;                         /* 0x102 */
    u8 occupiesCell;                  /* 0x103 */
    u8 cellOverride[0x10];            /* 0x104 */
    void (*update)(struct SolarRootEntry *);
};

struct SolarRootSource {
    u8 unknown0[0x94];
    s16 power; /* entries update only while positive */
};

struct SolarRootManager {
    struct Task task;
    u8 count;
    u8 pendingFlashes; /* bit n starts flash n */
    u8 flashTimers[2];
    u16 palettes[2][16];
    struct SolarRootEntry entries[4]; /* 0x5C */
    struct SolarRootSource *source;   /* 0x4BC */
};

typedef char SolarRootEntrySizeCheck[sizeof(struct SolarRootEntry) == 0x118 ? 1 : -1];
typedef char SolarRootManagerSizeCheck[sizeof(struct SolarRootManager) == 0x4C0 ? 1 : -1];

static inline void SolarRoot_SetFrame(struct DisplaySequenceSprite *sprite, u16 frame)
{
    sprite->frame = frame;
}

static inline void SolarRoot_SetUpdate(struct SolarRootEntry *entry,
                                       void (*update)(struct SolarRootEntry *))
{
    entry->update = update;
    entry->stateTimer = 0;
}

static inline void SolarRoot_SetState(struct SolarRootEntry *entry, u8 state)
{
    entry->state = state;
}

void SolarRoot_ResetEntryCooldown(struct SolarRootManager *, s32);
s32 SolarRoot_FindNearestActiveEntry(struct SolarRootManager *, struct ContactPosition *,
                                     struct ContactPosition *);
s32 SolarRoot_FindNearestEntryDistance(struct SolarRootManager *, struct ContactPosition *,
                                       struct ContactPosition *);
void AnimatedMarker_RegisterOccupiedCell(struct SolarRootEntry *);
void SolarRoot_RegisterCellEffect(struct SolarRootEntry *);
void SolarRoot_ApplyAnimationEvent(struct ContactCollider *, struct ContactCollider *, void *);
void SolarRoot_PlayImpactEffect(struct SolarRootEntry *);
void AnimatedMarker_BeginReveal(struct SolarRootEntry *);
void AnimatedMarker_BeginActive(struct SolarRootEntry *);
void SolarRoot_BeginCooldown(struct SolarRootEntry *);
void AnimatedMarker_BeginStateThree(struct SolarRootEntry *);
void SolarRoot_UpdateIdle(struct SolarRootEntry *);
void AnimatedMarker_TickActive(struct SolarRootEntry *);
void SolarRoot_UpdateCooldown(struct SolarRootEntry *);
void SolarRoot_RevealWhenCellVacant(struct SolarRootEntry *);
void SolarRoot_UpdateSharedFlash(struct SolarRootManager *);
s32 SolarRoot_UpdateManager(struct SolarRootManager *);
s32 GrowthManager_Destroy(struct SolarRootManager *);
void GrowthEffect_InitCollider(struct SolarRootEntry *);
void SolarRoot_InitEntryFromScript(struct SolarRootManager *);
u8 SolarRoot_GetEntryStateFromScript(void);
void SolarRoot_AddFromScript(void);
s32 SolarRoot_InitManager(struct SolarRootManager *);
struct SolarRootManager *SolarRoot_CreateManager(void);

void TerrainModifiers_RegisterCell(void *, u32, u32, u32, u32, u32);
void TerrainModifiers_UnregisterCell(void *);

#endif
