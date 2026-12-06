#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "ui/books/bestiary_homing_sprite.h"
// Turns a particle toward its target by at most the emitter turn rate while weaving with random alternating turn counters; moves it and eases its height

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
extern const s16 gUnk_086149C4[];
s32 Math_Atan2(s32, s32);
/* Turns the particle toward its target by at most the emitter's turn rate while
 * it moves there, weaving the other way while turn is negative. */
void Particle_UpdateWeavingHoming(u8 *actor, struct TurnParticle *p)
{
    struct TurnTarget *target = p->target;
    struct BestiaryHomingSprite *sprite = &p->sprite_at20;
    u8 *angle = &p->angle;
    s32 diff;
    s32 magnitude;
    s32 vx;
    s32 height;
    u8 current;
    s32 heading = Math_Atan2(target->x - sprite->x, target->z - sprite->z);
    if (p) {
        current = p->angle;
        diff = heading - current;
    } else {
        current = p->angle;
        diff = heading - current;
    }
    if (p->turn < 0) {
        magnitude = diff;
        if (diff < 0)
            magnitude = -diff;
        if (magnitude > actor[0x1e]) {
            *angle = current;
            *angle = (*angle) + actor[0x1e];
        } else {
            *angle = current + diff;
        }
        p->turn++;
        if (p->turn == 0) {
            u32 random;

            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            random = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            p->turn = (random & 0x3F) + 0x40;
        }
    } else {
        magnitude = diff;
        if (diff < 0)
            magnitude = -diff;
        if (magnitude > actor[0x1e])
            *angle = current - actor[0x1e];
        else
            *angle = current - diff;
        p->turn--;
        if (p->turn == 0) {
            u32 random;

            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            random = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            p->turn = -(random & 0x3F) - 0x40;
        }
    }
    vx = (gUnk_086149C4[(*angle + 0x40) & 0xFF] * p->speed) >> 12;
    p->vx = vx;
    p->vz = (gUnk_086149C4[*angle] * p->speed) >> 12;
    sprite->x += vx;
    height = target->y - sprite->y;
    if (height > 8)
        sprite->y += 8;
    else if (height < 8)
        sprite->y -= 8;
    else
        sprite->y = target->y;
    sprite->z += p->vz;
}
