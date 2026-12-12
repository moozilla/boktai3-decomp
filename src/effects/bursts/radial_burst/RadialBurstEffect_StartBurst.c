#include "engine/math/random.h"
#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"

struct RadialPosition {
    s16 x, y, z;
};

struct RadialParticleState {
    s16 x, y, z;
    u8 unk_06[0xA];
    u8 active;
    u8 tile;
    u8 angle;
    u8 unk_13;
    u16 timer;
    u16 speed;
    u8 unk_18[8];
    s16 vx, vy, vz;
    u8 unk_26[2];
    void (*update)(void *);
};

struct RadialParticle {
    u32 flags;
    u8 unk_04[0xB];
    u8 visible;
    u8 unk_10[8];
    struct RadialParticleState state;
};

struct RadialBurst {
    u8 unk_00[0x13A];
    u8 active;
    u8 unk_13B;
    void *graphics;
    struct RadialParticle particles[12];
};

extern s16 gSineTable[];
void SpriteDrawable_SelectTileFrame(void *, void *, u32);
void RadialBurstEffect_UpdateParticle(void *);

static inline s32 Scale12(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

void RadialBurstEffect_StartBurst(struct RadialBurst *owner, struct RadialPosition *origin)
{
    u32 angle = (u8)Random_NextSample();
    s32 i;

    for (i = 0; i < 12; i++) {
        struct RadialParticle *particle = &owner->particles[i];
        struct RadialParticleState *state = &particle->state;
        state->active = 1;
        state->angle = (Random_NextSample() & 15) + angle - 9;
        state->speed = (Random_NextSample() & 15) + 25;
        state->vx = Scale12(state->speed * gSineTable[(state->angle + 64) & 255]);
        state->vy = 0;
        state->vz = Scale12(state->speed * gSineTable[state->angle]);
        state->update = RadialBurstEffect_UpdateParticle;
        state->timer = 0;
        particle->flags &= ~1;
        SpriteDrawable_SelectTileFrame(particle, owner->graphics, state->tile);
        state->x = origin->x + state->vx;
        state->y = origin->y;
        state->z = origin->z + state->vz;
        particle->visible = 1;
        angle = (angle + 24) & 255;
    }
    owner->active = 1;
}
