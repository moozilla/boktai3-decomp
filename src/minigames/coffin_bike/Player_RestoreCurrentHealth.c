#include "minigames/coffin_bike/coffin_bike.h"
#include "system/game_state/game_state.h"

void Character_SetLowResourceColorEffect(void *, void *);

void CoffinBike_RestoreRiderLife(void)
{
    struct CoffinBike *bike = (struct CoffinBike *)gParticipantActors[0];
    if (bike) {
        bike->motion.style.initialWord = gGameState->savedRiderLife;
        Character_SetLowResourceColorEffect(&bike->motion.emitter, &bike->motion.style);
    }
}
