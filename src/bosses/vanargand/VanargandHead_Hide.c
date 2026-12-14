#include "global.h"
#include "engine/video/render.h"
#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_Hide(struct DepartureActor *actor)
{
    actor->foreground.sprite.flags |= 1;
    actor->accent.sprite.flags |= 1;
    if (actor->cameraActive) {
        u16 bits = 1;
        gDispCntShadow &= ~bits;
    } else {
        u16 bits = 3;
        gDispCntShadow &= ~bits;
    }
}
