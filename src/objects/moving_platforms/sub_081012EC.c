#include "objects/moving_platforms/named_object.h"

void MovingPlatform_PlayAdjacentExitSound(struct NamedObject *);
void MovingPlatform_EmitMovementTrail(struct NamedObject *);
u32 MovingPlatform_StepTowardTarget(struct SceneActorBody *, struct SceneActorRouteCursor *,
                                    struct ContactPosition *, u32, u32, s32);

void sub_081012EC(struct NamedObject *object)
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
