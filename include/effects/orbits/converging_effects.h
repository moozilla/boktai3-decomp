#ifndef GUARD_CONVERGING_EFFECTS_H
#define GUARD_CONVERGING_EFFECTS_H
#include "engine/engine.h"
#include "player/player.h"
#include "engine/math/monster_particle_random.h"
void ConvergingEffects_UpdateParticles(struct Player *);
void ConvergingEffects_EmitNearParticle(struct Player *, struct ContactPosition *);
void ConvergingEffects_EmitFarParticle(struct Player *, struct ContactPosition *);
void ConvergingEffects_RemoveSprites(struct Player *);
void ConvergingEffects_InitSprites(struct Player *);
#endif
