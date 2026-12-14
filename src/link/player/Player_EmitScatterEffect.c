#include "global.h"
#include "engine/math/scene_vec.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
#include "link/player/directional_particle_vector.h"

extern s16 gSineTable[];
void DirectionalEffect_AddParticle(void *, void *, void *, void *);

static inline s32 scale(s32 product)
{
    return product >= 0 ? product >> 12 : -((-product) >> 12);
}

void Player_EmitScatterEffect(void *task, struct ContactPosition *center, u32 yaw, u32 pitch,
                              void *arg)
{
    struct DirectionalParticleVector pos, vel;
    s32 r, v;
    pos.x = (ParticleRandom_ReadDirectSample(gRandomTable) & 0x1F) + center->x - 15;
    pos.y = (ParticleRandom_ReadDirectSample(gRandomTable) & 0x1F) + center->y - 15;
    pos.z = (ParticleRandom_ReadDirectSample(gRandomTable) & 0x1F) + center->z - 15;
    r = (ParticleRandom_ReadDirectSample(gRandomTable) & 3) + 5;
    vel.y = scale(gSineTable[(yaw + 64) & 255] * r);
    v = -scale(gSineTable[yaw & 255] * r);
    vel.x = scale(gSineTable[(pitch + 64) & 255] * v);
    vel.z = scale(gSineTable[pitch & 255] * v);
    DirectionalEffect_AddParticle(task, &pos, &vel, arg);
}
