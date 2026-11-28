#include "bosses/vanargand/scene_departure_display.h"

void *SceneActors_GetBySlot(u32);
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);

/* Script: restarts the burst on the actor in singleton slot 7 (registry 5856)
   with the timer given by keyword 't' (default 128). */
void VanargandHead_SetTimerFromScript(void)
{
    s32 time = 0x80;
    struct DepartureActor *actor = SceneActors_GetBySlot(7);
    if (actor) {
        if (Script_SeekToKeyword('t'))
            time = Script_GetValue();
        actor->burstTimer = time;
        actor->effectStyle = 3;
        actor->blinkFrame = 0;
        actor->blinkActive = 1;
    }
}
