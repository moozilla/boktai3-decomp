#include "bosses/vanargand/scene_departure_display.h"

// confidence=low: advances a display coordinate by four until the configured limit.
void VanargandHead_UpdateCoordinateAdvance(struct DepartureActor *actor)
{
    if (actor->entered) {
        actor->entered = 0;
        actor->motionState = 0;
    }
    actor->position.x += 4;
    if (actor->targetX < actor->position.x)
        actor->finished = 1;
    ActorDisplay_UpdateScreenAnchor(actor);
    ActorDisplay_UpdateForegroundSprite(actor);
    ActorDisplay_UpdateAccentSprite(actor);
}
