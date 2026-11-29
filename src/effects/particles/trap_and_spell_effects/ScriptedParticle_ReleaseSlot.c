#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scripted_particle.h"

void ScriptedParticle_ReleaseSlot(struct ScriptedParticle *particle)
{
    Sprite_Remove(&particle->sprite);
    particle->index = -1;
    particle->state = 0;
}
