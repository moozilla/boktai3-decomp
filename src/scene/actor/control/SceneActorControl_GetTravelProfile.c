#include "engine/math/math_shift.h"
#include "scene/actor/scene_actor_control_helpers.h"
static const u32 sSceneActorControlTravelProfiles[8] = {0x2, 0x3, 0x4, 0x6, 0x7, 0x9, 0xA, 0xC};

u32 SceneActorControl_GetTravelProfile(struct ChaseActor *actor)
{
    struct SceneActorControlMotionState *state = SceneActorControl_GetMotionState(actor);
    s32 sample;
    s32 index;
    sample = abs(Math_ShiftTowardZero(state->field3E0, 7));
    index = sample;
    if (index > 7)
        index = 7;
    {
        u32 mask = 8;
        if (SceneActorControl_TestFlags(state->flags3D4, mask))
            return sSceneActorControlTravelProfiles[index] + 6;
        return sSceneActorControlTravelProfiles[index];
    }
}
