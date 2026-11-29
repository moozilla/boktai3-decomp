#include "objects/quest_barriers/quest_barrier.h"
#include "engine/math/monster_particle_random.h"
#include "scene/collision/packed_contact_vector.h"
void QuestBarrier_EmitBreakParticles(struct BreakableProp *prop)
{
    struct AnimatedParticleConfig config;
    struct ContactPosition position;
    s32 i;
    config.type = 2;
    config.flags = 0;
    config.speed = 64;
    config.vertical = 3;
    config.verticalRange = 6;
    config.horizontal = 2;
    config.horizontalRange = 2;
    config.pitch = 60;
    config.pitchRange = 8;
    config.yaw = 0;
    config.yawRange = 255;
    config.verticalStart = 255;
    config.verticalStartRange = 0;
    config.verticalDecay = 255;
    config.verticalDecayRange = 0;
    config.horizontalStart = 255;
    config.horizontalStartRange = 0;
    config.horizontalDecay = 255;
    config.horizontalDecayRange = 0;
    for (i = 0; i < 6; i++) {
        position = prop->sprite.position;
        {
            union ParticleRandomTableSource source = {gRandomTable};
            position.x += Mod(ParticleRandom_ReadDirectSample(source.table), 300) - 150;
            position.y += Mod(ParticleRandom_ReadDirectSample(source.table), 300);
            position.z += Mod(ParticleRandom_ReadDirectSample(source.table), 300) - 150;
            ImpactBurst_Create(1, &position, &config);
        }
    }
}
