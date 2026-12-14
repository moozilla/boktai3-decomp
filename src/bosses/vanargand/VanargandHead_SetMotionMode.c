#include "bosses/vanargand/scene_departure_display.h"
#include "effects/screen/background_controller.h"
#include "effects/particles/scene_debris_types.h"

s32 Player_GetHorizontalVelocity(s32);

void VanargandHead_SetMotionMode(struct DepartureActor *actor, u32 mode)
{
    if (actor->base.locked == 1)
        actor->position.x = (actor->screen.x + gSceneCamera->scroll.x) << 12;
    actor->base.locked = mode;
    if (mode == 0) {
        actor->targetX = actor->screen.x;
        actor->velocity = Player_GetHorizontalVelocity(actor->playerIndex);
        DepartureActor_StartPhase(actor, 0, 0, 1);
    } else {
        actor->targetX = actor->screen.x;
        actor->targetMode = 1;
        DepartureActor_StartPhase(actor, 1, 0, 3);
    }
}
