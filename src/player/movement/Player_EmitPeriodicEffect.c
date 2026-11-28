#include "global.h"
#include "player/player.h"

void SceneActor_SpawnModeParticles(struct Player *);

void Player_EmitPeriodicEffect(struct Player *p)
{
    SceneActor_SpawnModeParticles(p);
    p->particleEmissionCount++;
}
