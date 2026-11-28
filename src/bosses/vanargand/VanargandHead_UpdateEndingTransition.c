#include "bosses/vanargand/scene_departure_display.h"
#include "bosses/vanargand/vanargand_head_transition.h"

void SceneMover_InterpolateScreenX(struct DepartureActor *, s32);
void VanargandHead_UpdatePaletteDispersal(struct DepartureActor *);
void sub_081EEE30(void);
void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);

void VanargandHead_UpdateEndingTransition(struct DepartureActor *actor)
{
    struct VanargandHeadTransition *motion = (struct VanargandHeadTransition *)actor;
    if (VanargandHead_TakeActionEntry(motion) == TRUE) {
        VanargandHead_TransitionTo(motion, (void (*)(void))SceneMover_InterpolateScreenX);
        actor->targetX = 100;
        actor->endingPhase = 0;
        actor->endingDelay = 0;
    }
    switch (actor->endingPhase) {
        case 0:
            if (motion->actionFlags[0]) {
                VanargandHead_TransitionTo(motion, sub_081EEE30);
                actor->endingPhase++;
            }
            break;
        case 1:
            if (((struct DepartureActor *)motion)->health <= 0) {
                VanargandHead_TransitionTo(motion,
                                           (void (*)(void))VanargandHead_UpdatePaletteDispersal);
                actor->endingPhase++;
            }
            if (motion->actionTimer > 600) {
                actor->targetX = 160;
                VanargandHead_TransitionTo(motion, (void (*)(void))SceneMover_InterpolateScreenX);
                actor->endingPhase = 3;
            }
        case 2:
            if (motion->actionFlags[0]) {
                ScreenTransition_SendCommand(1, 3, 0x1f, 0x1f, 0x1f, 0xFFFF, 0);
                actor->endingPhase = 4;
            }
            break;
        case 3:
            if (motion->actionFlags[0])
                VanargandHead_TransitionTo(motion, sub_081EEE30);
            break;
        case 4:
            if (actor->endingDelay > 8)
                VanargandHead_TransitionTo(motion, sub_081EEE30);
            actor->endingDelay++;
            break;
    }
    motion->actionTimer++;
}
