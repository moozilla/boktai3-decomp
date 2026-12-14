#include "engine/math/math_shift.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "monsters/bat.h"
static u32 sSceneActorControlTravelProfiles[8] = {0x2, 0x3, 0x4, 0x6, 0x7, 0x9, 0xA, 0xC};

u32 SceneActorControl_GetTravelProfile(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    s32 sample;
    s32 index;
    sample = abs(Math_ShiftTowardZero(bat->curveProgress, 7));
    index = sample;
    if (index > 7)
        index = 7;
    {
        u32 mask = BAT_FLAG_DIVING;
        if (SceneActorControl_TestFlags(bat->flags, mask))
            return sSceneActorControlTravelProfiles[index] + 6;
        return sSceneActorControlTravelProfiles[index];
    }
}
