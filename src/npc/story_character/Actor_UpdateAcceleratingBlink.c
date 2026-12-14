#include "npc/manager/scene_actor_lifecycle.h"
u32 Actor_UpdateAcceleratingBlink(struct SceneActor *p, s32 ticks, s32 phases)
{
    s32 phase;
    if (ticks > (phases * (phases + 1)) >> 1)
        return 1;
    for (phase = 0; phase < phases; phase++) {
        ticks -= phases - phase;
        if (ticks <= 0)
            break;
    }
    if ((phase & 1) == 0)
        SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_HIDDEN);
    return 0;
}
