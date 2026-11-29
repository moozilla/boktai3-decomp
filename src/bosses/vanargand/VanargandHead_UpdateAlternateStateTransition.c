#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdatePaletteDispersal(void);

void VanargandHead_UpdateAlternateStateTransition(struct StateActor *actor)
{
    if (StateActor_ConsumeActionEntry(actor) == TRUE) {
        VanargandHead_TransitionTo(actor, VanargandHead_UpdatePaletteDispersal);
    }
    actor->actionTimer++;
}
