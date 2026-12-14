#ifndef GUARD_SCENE_ACTOR_CONTROL_MOTION_H
#define GUARD_SCENE_ACTOR_CONTROL_MOTION_H
#include "scene/actor/scene_actor_control_phase.h"
#include "engine/video/display_animation.h"
void Bat_InstallActionCallbacks(struct ChaseActor *);
void Bat_LeaveRoost(struct ChaseActor *);
void Bat_UpdateHoverHeight(struct ChaseActor *);
void SceneActorControl_TickSway(struct ChaseActor *);
#endif
