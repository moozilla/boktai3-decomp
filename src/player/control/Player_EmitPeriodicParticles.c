#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
#include "scene/collision/contact_actor.h"
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
void Player_EmitPeriodicParticles(struct Player *p)
{
    struct ContactPosition spread, position;
    if (gGameState->playerParticleRate) {
        if (gGameState->playerParticleRate <= 2499)
            p->particleCadenceCounter++;
        else
            p->particleCadenceCounter += 2;
        if (p->particleCadenceCounter > 15) {
            if (p->actionMode == 3 || p->actionMode == 4) {
                position = p->colliderPosition;
                spread.x = 32;
                spread.y = 32;
                spread.z = 32;
            } else {
                position = p->body.position;
                position.y += 360;
                spread.x = 32;
                spread.y = 32;
                spread.z = 32;
            }
            SparkParticle_Spawn(&position, 1, &spread, 0, 0, 6, 3, 2);
            p->particleCadenceCounter = 0;
        }
    }
}
