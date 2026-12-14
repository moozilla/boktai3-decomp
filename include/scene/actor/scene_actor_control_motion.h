#ifndef GUARD_SCENE_ACTOR_CONTROL_MOTION_H
#define GUARD_SCENE_ACTOR_CONTROL_MOTION_H
#include "scene/actor/scene_actor_control_phase.h"
#include "engine/video/display_animation.h"
void SceneActorControl_SetDefaultPreset(struct ChaseActor *);
void SceneActorControl_ConsumeLiftFlag(struct ChaseActor *);
void SceneActorControl_TickGroundBob(struct ChaseActor *);
void SceneActorControl_TickSway(struct ChaseActor *);
#endif
