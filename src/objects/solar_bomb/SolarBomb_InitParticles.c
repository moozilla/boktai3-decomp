#include "objects/solar_bomb.h"
#include "engine/math/monster_particle_random.h"
#include "engine/math/scene_vec_polar.h"
// Initializes the eight gather particles at random angle and radius around the bomb source

void ParticleSprite_Initialize(void *, void *, u32);
void Effect_SetOrigin(void *, s32, s32);
void Effect_SetPalette(void *, u32);
void SpriteDrawable_SelectTileFrame(void *, void *, u32);

void SolarBomb_InitParticles(struct SolarBomb *bomb)
{
    s32 i;
    u32 initialAngle;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    initialAngle = *(const u8 *)&gRandomTable[gRandomIndex];
    bomb->particleResource = AnimData_FindEntry(0x1c1e);
    for (i = 0; i < 8; i++) {
        struct SolarBombParticle *particle = &bomb->particles[i];
        ParticleSprite_Initialize(particle, bomb->particleResource, 0);
        Effect_SetOrigin(particle, -4, -4);
        SpriteDrawable_SelectTileFrame(particle, bomb->particleResource, 7);
        Effect_SetPalette(particle, 1);
        {
            const u16 *samples = gRandomTable;
            u32 sample;
            sample = ParticleRandom_ReadDirectSample(samples);
            bomb->particles[i].angle = (initialAngle + i * 32 + (sample & 15)) & 255;
            gRandomIndex = (gRandomIndex + 1) & 1023;
            samples = ParticleRandom_SampleAddress(samples, gRandomIndex);
            sample = *samples;
            bomb->particles[i].radius = (sample & 0x1FF) + 256;
        }
        particle->position.x =
            bomb->source.x +
            SceneVec_TruncateComponent(bomb->particles[i].radius *
                                       gSineTable[(bomb->particles[i].angle + 64) & 255]);
        particle->position.y = 300 + bomb->source.y;
        particle->position.z = bomb->source.z + SceneVec_TruncateComponent(
                                                    bomb->particles[i].radius *
                                                    gSineTable[bomb->particles[i].angle & 255]);
        particle->renderMode = 2;
        particle->palette = 0xec;
    }
}
