#include "engine/math/math_shift.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_reaction.h"
#include "monsters/bat.h"
extern s16 gSineTable[];
void Bat_UpdateTakeOffAnimation(struct ChaseActor *);
void Bat_RestartFlight(struct ChaseActor *);

static inline void SetPolarMotion(struct ContactPosition *m, u32 angle, s32 radius)
{
    m->x = Math_ShiftTowardZero(gSineTable[(angle + 0x40) & 0xFF] * radius, 12);
    m->y = 0;
    m->z = Math_ShiftTowardZero(gSineTable[angle] * radius, 12);
}

void Bat_UpdateTakeOff(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, Bat_UpdateTakeOffAnimation, 35);
        {
            u32 *flags = &actor->base.statusFlags;
            u32 mask = ~0x100000;
            *flags &= mask;
        }
        SetPolarMotion(&actor->base.secondaryMotion, actor->base.body.direction, 4);
        actor->base.secondaryMotion.y = 10;
    }
    if (actor->base.stepDone && (s16)actor->base.heightOffset < bat->height - 20)
        Bat_RestartFlight(actor);
    else
        ++actor->base.stateTimer;
}
