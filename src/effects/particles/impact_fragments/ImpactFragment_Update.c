#include "effects/particles/directional_particles.h"
s32 ImpactFragment_Update(void *unused, struct DirectionalParticle *particle)
{
    struct DirectionalParticleMotion *motion = &particle->motion;
    struct ContactPosition *position = &particle->position;
    position->x += motion->velocity.x;
    position->y += motion->velocity.y;
    position->z += motion->velocity.z;
    if (particle->age >= motion->lifetime)
        return 1;
    return 0;
}
