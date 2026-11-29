#include "global.h"
#include "engine/ram.h"
#include "player/effects/player_attack_particles.h"

void PlayerAttackEffect_SetEmissionState(u32 state)
{
    if (gPlayerAttackEffect != NULL) {
        if (gPlayerAttackEffect->previous != state)
            gPlayerAttackEffect->frame = 0;
        gPlayerAttackEffect->current = state;
    }
}
