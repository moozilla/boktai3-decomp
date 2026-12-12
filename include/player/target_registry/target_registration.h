#ifndef GUARD_TARGET_REGISTRATION_H
#define GUARD_TARGET_REGISTRATION_H

#include "player/target_registry/target_registry.h"

/* Registering an existing entry refreshes the object and callback.
 * The kind is fixed on insertion. */
s32 TargetRegistry_RegisterActor(struct MotionTarget *, struct SceneActorBody *,
                                 MotionActorCallback);
s32 TargetRegistry_RegisterSceneActor(struct MotionTarget *, struct ContactCollider *,
                                      MotionColliderCallback);
void SceneLink_RemoveNode(struct MotionTarget *);

#endif
