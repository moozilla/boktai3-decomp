#ifndef GUARD_SOLAR_BOMB_H
#define GUARD_SOLAR_BOMB_H

#include "global.h"
#include "engine/engine.h"
#include "engine/video/sprite.h"
#include "player/player.h"
#include "scene/collision/contact_position.h"
#include "scene/scene_animation.h"

enum { SOLAR_BOMB_BLAST_FLAGS = 0x241004 };

struct SolarBombParticle {
    u32 flags;
    u8 unknown4[11];
    u8 renderMode, palette; /* 0x0F */
    u8 unknown11[7];
    struct ContactPosition position; /* 0x18 */
    u8 unknown20[8];
    u16 angle, radius; /* 0x28 */
};

/* owner->unk4EF counts the owner's live bombs. */
struct SolarBomb {
    struct Task task;
    struct Player *owner;                  /* 0x18 */
    struct DisplaySequenceSprite sprite;   /* 0x1C */
    struct SceneAnimation graphics;        /* 0x48 */
    struct ContactPosition source;         /* 0x64: ground position the sprite follows */
    struct SolarBombParticle particles[8]; /* 0x6C */
    void *particleResource;                /* 0x1CC */
    u16 primed;                            /* 0x1D0 */
    u16 threshold;                         /* 0x1D2: fuse length of each blink stage */
    u16 timer;                             /* 0x1D4 */
    u16 linger;                            /* 0x1D6 */
    u8 unknown1D8[2];
    u16 age;                           /* 0x1DA: frames in the current state */
    void (*state)(struct SolarBomb *); /* 0x1DC */
};

typedef char SolarBombSizeCheck[sizeof(struct SolarBomb) == 0x1E0 ? 1 : -1];

void SolarBomb_SetState(struct SolarBomb *, void (*)(struct SolarBomb *));
void SolarBomb_UpdateGather(struct SolarBomb *);
void SolarBomb_UpdateCountdown(struct SolarBomb *);
void MovingEffect_AdvanceLifetime(struct SolarBomb *);
u32 SolarBomb_OnTaskUpdate(struct SolarBomb *);
s32 SolarBomb_OnTaskDestroy(struct SolarBomb *);
void SolarBomb_InitSprite(struct SolarBomb *);
void SolarBomb_InitParticles(struct SolarBomb *);
struct SolarBomb *SolarBomb_Create(struct Player *, struct ContactPosition *, s32);

#endif
