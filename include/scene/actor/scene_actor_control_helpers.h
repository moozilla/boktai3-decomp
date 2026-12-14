#ifndef GUARD_SCENE_ACTOR_CONTROL_HELPERS_H
#define GUARD_SCENE_ACTOR_CONTROL_HELPERS_H
#include "scene/actor/scene_actor_control_motion.h"
/* Phase-dependent helper contracts for actor3D0's control context. */
struct SceneActorControlPositionView {
    u8 unknown0[0x3FC];
    struct ContactPosition position;
};
void Bat_SetCurveEndpoints(struct ChaseActor *, const struct ContactPosition *);
s32 Bat_AdvanceCurve(struct ChaseActor *);
void Bat_StartCurve(struct ChaseActor *, const struct ContactPosition *);
static inline u8 SceneActorControl_TestFlags(u32 flags, u32 mask)
{
    if (flags & mask)
        return 1;
    return 0;
}
void Bat_WakeFromRoost(struct ChaseActor *);
void Bat_RestartFlight(struct ChaseActor *);
void Bat_BounceOffTerrain(struct ChaseActor *);
#endif
