#include "objects/moving_platforms/named_object.h"
// State callback: steps toward the route target; on arrival enters state 3 stage 1 and plays the exit sound; otherwise emits the movement trail

void MovingPlatform_PlayAdjacentExitSound(struct NamedObject *);
void MovingPlatform_EmitMovementTrail(struct NamedObject *);
u32 MovingPlatform_StepTowardTarget(struct SceneActorBody *, struct SceneActorRouteCursor *,
                                    struct ContactPosition *, u32, u32, s32);

void MovingPlatform_UpdateTravelToTarget(struct NamedObject *object)
{
    if ((u8)MovingPlatform_StepTowardTarget(&object->body, &object->route, &object->motion,
                                            (s16)object->speed, (s16)object->speed,
                                            (s16)object->speed)) {
        object->state = 3;
        object->stage = 1;
        MovingPlatform_PlayAdjacentExitSound(object);
    } else {
        MovingPlatform_EmitMovementTrail(object);
    }
}
