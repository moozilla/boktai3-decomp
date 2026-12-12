#ifndef GUARD_OBJECTS_STRIKE_CRYSTAL_H
#define GUARD_OBJECTS_STRIKE_CRYSTAL_H
#include "global.h"
#include "scene/collision/contact_collider.h"
#include "objects/scene_object.h"
#include "engine/task.h"

// When this crystal runs out of health it immediately refills and releases
// life pickups (EffectManager_SpawnParticlesAt with effect type one).

struct EmitterVec {
    s16 x, y, z, pad;
};

struct EmitterSprite {
    u32 flags; // bit 0: hidden
    u8 pad4[12];
    u16 frame;
    u8 pad12[10];
    struct EmitterVec position;
    u8 tail[8];
};

struct StrikeCrystal {
    struct Task task;
    u16 id, pad1A;
    u8 pad1C[4];
    void *scene; // the scene (owner) this emitter belongs to; hidden when not current
    s16 health;
    u16 maximum, cooldown, phase, timer, flash;
    u8 rising, pad31;
    s16 baseY, offset; // vertical bobbing around baseY
    u16 count, amount; // life pickups per burst and life restored per pickup
    u16 pad3A;
    struct SceneAnimation resource;
    struct EmitterSprite sprite;
    u8 shadow[64];
    struct SceneCollider collider;
};

void StrikeCrystal_ReceiveHit(struct ContactCollider *, struct ContactCollider *, struct StrikeCrystal *);
s32 StrikeCrystal_Update(struct StrikeCrystal *);
u32 StrikeCrystal_Destroy(struct StrikeCrystal *);
s32 StrikeCrystal_Initialize(struct StrikeCrystal *, u32, u32);
void *StrikeCrystal_Create(u32, u32);

/* Engine helpers. */
s32 EffectManager_SpawnParticlesAt(s32, u32, s32, struct EmitterVec *, void *, s32, s32);
void *Region_FindContaining(void *);
void Shadow_Destroy(void *);
void Shadow_Initialize(void *, void *, u32);

#endif
