#include "bosses/vanargand/scene_departure_display.h"

void Sprite_Remove(void *);

void VanargandHead_RemoveSprites(struct DepartureActor *actor)
{
    Sprite_Remove(&actor->foreground);
    Sprite_Remove(&actor->accent);
}
