#include "bosses/vanargand/scene_departure_display.h"
#include "effects/screen/background_controller.h"
#include "effects/particles/scene_debris_types.h"

void *SceneActors_GetBySlot(u32);
s32 Script_GetKeywordValue(s32, s32);

void VanargandHead_SetMotionModeFromScript(void)
{
    struct DepartureActor *actor = SceneActors_GetBySlot(7);
    if (actor) {
        u32 mode;
        if (actor->base.locked == 1)
            actor->position.x = (actor->screen.x + gSceneCamera->scroll.x) << 12;
        mode = Script_GetKeywordValue(0x69, 0);
        actor->base.locked = mode;
        if ((u8)mode == 0) {
            actor->targetX = actor->screen.x;
            DepartureActor_StartPhase(actor, 0, 0, 1);
        } else {
            actor->targetX = actor->screen.x;
            actor->targetMode = 1;
            DepartureActor_StartPhase(actor, 1, 0, 3);
        }
    }
}
