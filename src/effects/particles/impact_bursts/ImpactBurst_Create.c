#include "engine/ram.h"
#include "effects/particles/animated_particle.h"
#include "engine/math/monster_particle_random.h"
#include "engine/video/display_sequence_sprite.h"
#include "ui/hud/scene_indicator.h"
#include "effects/particles/impact_burst.h"

struct AnimatedParticleManager *ImpactBurstManager_Create(int, int);
int Mod(int, int);

int AnimatedParticle_PriorityFromFlags(int);
void Anim_SetDurationScale(void *, int);
void Sprite_LinkToList(void *, int);
static inline int scale12(int a, int b)
{
    int x = a * b;
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}
int ImpactBurst_Create(int count, struct ContactPosition *position,
                       struct AnimatedParticleConfig *config)
{
    int i, emitted;
    if (!gAnimatedParticleManager && !ImpactBurstManager_Create(0, 0))
        return -1;
    emitted = 0;
    for (i = 0; i < 32; i++) {
        struct AnimatedParticle *particle =
            &((struct AnimatedParticleManager *)gAnimatedParticleManager)->pieces[i];
        struct DisplaySequenceSprite *sprite = &particle->sprite;
        if (!particle->active) {
            int pitch, yaw;
            particle->active = 1;
            particle->type = config->type;
            particle->timer = 0;
            if (!config->verticalRange)
                particle->verticalScale = config->vertical;
            else
                particle->verticalScale =
                    config->vertical +
                    Mod(ParticleRandom_ReadDirectSample(gRandomTable), config->verticalRange);
            if (!config->horizontalRange)
                particle->horizontalScale = config->horizontal;
            else
                particle->horizontalScale =
                    config->horizontal +
                    Mod(ParticleRandom_ReadDirectSample(gRandomTable), config->horizontalRange);
            if (!config->pitchRange)
                pitch = config->pitch;
            else
                pitch = config->pitch +
                        Mod(ParticleRandom_ReadDirectSample(gRandomTable), config->pitchRange);
            if (!config->yawRange)
                yaw = config->yaw;
            else
                yaw = config->yaw +
                      Mod(ParticleRandom_ReadDirectSample(gRandomTable), config->yawRange);
            if (!config->verticalStartRange)
                particle->verticalStart = config->verticalStart;
            else
                particle->verticalStart =
                    config->verticalStart +
                    Mod(ParticleRandom_ReadDirectSample(gRandomTable), config->verticalStartRange);
            if (!config->horizontalStartRange)
                particle->horizontalStart = config->horizontalStart;
            else
                particle->horizontalStart =
                    config->horizontalStart + Mod(ParticleRandom_ReadDirectSample(gRandomTable),
                                                  config->horizontalStartRange);
            if (config->flags & 1)
                sprite->flags |= 512;
            else {
                sprite->flags &= ~512;
                sprite->flags &= ~1024;
            }
            if (config->flags & 2)
                sprite->flags |= 16;
            else
                sprite->flags &= ~16;
            particle->direction.x = gUnk_086149C4[(yaw + 64) & 255];
            particle->direction.y = gUnk_086149C4[pitch & 255];
            particle->direction.z = gUnk_086149C4[yaw & 255];
            particle->velocity.x = scale12(particle->direction.x, particle->horizontalScale);
            particle->velocity.y = scale12(particle->direction.y, particle->verticalScale);
            particle->velocity.z = scale12(particle->direction.z, particle->horizontalScale);
            if (particle->type == 5) {
                AnimData_Load(&particle->resource, 0x61f9);
                AnimData_SelectPaletteBank(&particle->resource, 0x29f);
                IndicatorSprite_SetFrame(&particle->sprite, 32);
                Anim_SetSequence(
                    &particle->anim,
                    ((struct AnimatedParticleManager *)gAnimatedParticleManager)->resources[1], 6,
                    0, 0);
            } else if (particle->type == 6) {
                AnimData_Load(&particle->resource, 0x61f9);
                AnimData_SelectPaletteBank(&particle->resource, 0x2a7);
                IndicatorSprite_SetFrame(&particle->sprite, 32);
                Anim_SetSequence(
                    &particle->anim,
                    ((struct AnimatedParticleManager *)gAnimatedParticleManager)->resources[1], 6,
                    0, 0);
            } else if (particle->type == 7) {
                AnimData_Load(&particle->resource, 0x61f9);
                AnimData_SelectPaletteBank(&particle->resource, 0x2a6);
                IndicatorSprite_SetFrame(&particle->sprite, 45);
                Anim_SetSequence(
                    &particle->anim,
                    ((struct AnimatedParticleManager *)gAnimatedParticleManager)->resources[1], 8,
                    0, 0);
            } else {
                AnimData_Load(&particle->resource, 0x4384);
                AnimData_SelectPaletteBank(&particle->resource, particle->type + 182);
                Anim_SetSequence(
                    &particle->anim,
                    ((struct AnimatedParticleManager *)gAnimatedParticleManager)->resources[0], 0,
                    0, 0);
            }
            DisplaySequence_StepSprite(sprite, &particle->anim);
            sprite->position = *position;
            sprite->priority = AnimatedParticle_PriorityFromFlags(config->flags);
            Anim_SetDurationScale(&particle->anim, config->speed);
            Sprite_LinkToList(sprite, 0);
            if (emitted++ >= count)
                return 0;
        }
    }
    return -1;
}
