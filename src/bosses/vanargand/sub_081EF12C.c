#include "bosses/vanargand/scene_departure_display.h"

void sub_081EF12C(struct DepartureActor *actor)
{
    if (actor->entered)
        actor->entered = 0;
}
