#include "bosses/vanargand/timed_sprite.h"

void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void *, void *);
s32 TimedSprite_Init(struct TimedSprite *, struct ContactPosition *, s32, s32);
s32 VanargandHead_UpdateImpactSprite(struct TimedSprite *);
u32 VanargandHead_DestroyImpactSprite(struct TimedSprite *);

struct TimedSprite *VanargandHead_CreateImpactSprite(struct ContactPosition *position, s32 frame,
                                                     s32 sinkSpeed)
{
    struct TimedSprite *effect = Task_Create(10, sizeof(struct TimedSprite));
    if (effect) {
        Task_SetCallbacks(effect, VanargandHead_UpdateImpactSprite,
                          VanargandHead_DestroyImpactSprite);
        if (TimedSprite_Init(effect, position, frame, sinkSpeed) < 0) {
            Task_Kill(effect);
            return 0;
        }
    }
    return effect;
}
