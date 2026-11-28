#ifndef GUARD_BOSSES_VANARGAND_SPRITE_PARTICLES_H
#define GUARD_BOSSES_VANARGAND_SPRITE_PARTICLES_H

#include "engine/task.h"
#include "engine/video/display_sequence.h"
#include "engine/video/sprite.h"
#include "effects/projectiles/contact_swarm_sprite.h"
#include "scene/collision/contact_position.h"

struct VanargandParticle;

/* What a caller asks for when emitting a particle; each particle keeps a copy. */
struct VanargandParticleParams {
    u16 flags;
    u16 lifetime;
    u8 unknown4[2];
    s8 direction;
    u8 unknown7;
    u32 speed;
    u32 (*update)(struct VanargandParticle *particle, s32 index);
    s32 velocityX, velocityY, velocityZ;
    u8 unknown1C[4];
    u32 resource;
    u32 frame;
    s32 paletteBank;
    u32 script;
    u16 sequence;
    u8 unknown32[2];
};

struct VanargandParticle {
    u32 timer;
    u8 unknown4[0xC];
    struct ContactPosition heading;
    s32 x, y, z;
    u8 unknown24[4];
    struct DisplaySequenceState animation;
    struct VanargandParticleParams params;
    struct SpriteRenderResource resource;
    struct ContactSwarmSprite sprite;
    void *sequenceResource;
};

struct VanargandParticlePool {
    struct Task task;
    u32 activeMask;
    struct VanargandParticle entries[32];
};

#endif
