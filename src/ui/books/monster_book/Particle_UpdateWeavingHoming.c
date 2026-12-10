#include "global.h"
#include "engine/math/monster_particle_random.h"
#include "player/effects/player_particle_cloud.h"
#include "ui/books/bestiary_homing_sprite.h"

struct TurnTarget {
    s16 x, y, z;
};

struct TurnParticle {
    u8 state;
    u8 pad1[2];
    u8 speed;
    u8 angle;
    s8 turn;
    u8 pad6[6];
    s16 vx;
    u8 padE[2];
    s16 vz;
    u8 pad12[0xA];
    struct TurnTarget *target;
    struct BestiaryHomingSprite sprite_at20;
};

extern s16 gSineTable[];
s32 Math_Atan2(s32, s32);

void Particle_UpdateWeavingHoming(u8 *actor, struct TurnParticle *particle)
{
    const struct CloudTask *emitter = (const void *)actor;
    struct TurnTarget *target = particle->target;
    struct BestiaryHomingSprite *sprite = &particle->sprite_at20;
    u8 *angle = &particle->angle;
    s32 difference;
    s32 height;

    difference = Math_Atan2(target->x - sprite->x, target->z - sprite->z) - particle->angle;
    if (particle->turn < 0) {
        s32 magnitude = difference < 0 ? -difference : difference;
        *angle += magnitude > emitter->duration ? emitter->duration : difference;
        if (++particle->turn == 0) {
            s8 durationJitter =
                ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 63;
            particle->turn = durationJitter + 64;
        }
    } else {
        s32 magnitude = difference < 0 ? -difference : difference;
        *angle -= magnitude > emitter->duration ? emitter->duration : difference;
        if (--particle->turn == 0) {
            s8 durationJitter =
                ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 63;
            particle->turn = -durationJitter - 64;
        }
    }

    particle->vx = (gSineTable[(*angle + 64) & 255] * particle->speed) >> 12;
    particle->vz = (gSineTable[*angle] * particle->speed) >> 12;
    sprite->x += particle->vx;
    height = target->y - sprite->y;
    if (height > 8)
        sprite->y += 8;
    else if (height < 8)
        sprite->y -= 8;
    else
        sprite->y = target->y;
    sprite->z += particle->vz;
}
