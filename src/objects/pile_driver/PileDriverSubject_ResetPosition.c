#include "engine/math/monster_particle_random.h"
#include "objects/pile_driver/pile_driver_subject.h"
void PileDriverSubject_ResetPosition(struct PileDriverSubject *subject)
{
    subject->drawable.position = subject->home;
    subject->positionReset = 1;
    subject->drawable.position.x += Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) - 5;
    subject->drawable.position.z += Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) - 5;
}
