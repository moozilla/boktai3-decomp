#include "bosses/vanargand/scene_departure_display.h"

void SceneMover_InterpolateScreenX(struct DepartureActor *, s32);
void VanargandHead_UpdatePaletteDispersal(struct DepartureActor *);
void VanargandHead_UpdateEndingIdle(void);
void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);

void VanargandHead_UpdateEndingTransition(struct DepartureActor *actor)
{
    struct StateActor *base = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(base) == TRUE) {
        VanargandHead_TransitionTo(base, SceneMover_InterpolateScreenX);
        actor->targetX = 100;
        actor->endingPhase = 0;
        actor->endingDelay = 0;
    }
    switch (actor->endingPhase) {
        case 0:
            if (base->actionFinished) {
                VanargandHead_TransitionTo(base, VanargandHead_UpdateEndingIdle);
                actor->endingPhase++;
            }
            break;
        case 1:
            if (base->health <= 0) {
                VanargandHead_TransitionTo(base, VanargandHead_UpdatePaletteDispersal);
                actor->endingPhase++;
            }
            if (base->actionTimer > 600) {
                actor->targetX = 160;
                VanargandHead_TransitionTo(base, SceneMover_InterpolateScreenX);
                actor->endingPhase = 3;
            }
        case 2:
            if (base->actionFinished) {
                ScreenTransition_SendCommand(1, 3, 0x1f, 0x1f, 0x1f, 0xFFFF, 0);
                actor->endingPhase = 4;
            }
            break;
        case 3:
            if (base->actionFinished)
                VanargandHead_TransitionTo(base, VanargandHead_UpdateEndingIdle);
            break;
        case 4:
            if (actor->endingDelay > 8)
                VanargandHead_TransitionTo(base, VanargandHead_UpdateEndingIdle);
            actor->endingDelay++;
            break;
    }
    base->actionTimer++;
}
