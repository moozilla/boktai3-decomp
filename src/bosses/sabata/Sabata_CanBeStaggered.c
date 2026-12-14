#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

/* Sabata_SelectStep asks this after a spin or a summon: the step ended with a frontal contact
 * whose collider carried stat reward bits 0-2 (proximityRewardFlags), the player is in no
 * special action, and the spin had not touched anything yet (impactCount). Then he staggers
 * (SABATA_STEP_STAGGER, then SABATA_STEP_DAZED). */
s32 Sabata_CanBeStaggered(struct Sabata *sabata)
{
    if (!(sabata->lastStep == SABATA_STEP_SPIN_ATTACK || sabata->lastStep == SABATA_STEP_SUMMON))
        return 0;
    if (sabata->stepOutcome != SABATA_OUTCOME_FRONTAL_CONTACT)
        return 0;
    if (!(sabata->proximityRewardFlags & 7))
        return 0;
    if (sabata->base.players[0]->actionMode)
        return 0;
    if (sabata->impactCount)
        return 0;
    return 1;
}
