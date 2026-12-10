#include "player/target_registry/target_registry_registration.h"

s32 TargetRegistry_RegisterActor(struct MotionTarget *entry, struct SceneActorBody *target,
                                 s32 (*onTarget)(void *, s32, s32))
{
    union MotionTargetObject object;
    struct MotionTargets *list = gSceneLinkList;

    if (list == NULL)
        return 0;
    object.actor = target;
    if (TargetRegistry_RegisterEntry(list, entry, object, onTarget, MOTION_TARGET_KIND_ACTOR) !=
        NULL)
        return 1;
    return 0;
}
