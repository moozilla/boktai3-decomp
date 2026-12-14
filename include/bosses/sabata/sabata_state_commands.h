#ifndef GUARD_SABATA_STATE_COMMANDS_H
#define GUARD_SABATA_STATE_COMMANDS_H
#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

static inline u8 SabataState_TakeEntryTrigger(struct Sabata *actor)
{
    if (actor->base.actionEnter) {
        actor->base.actionEnter = 0;
        actor->base.actionFinished = 0;
        return 1;
    }
    return 0;
}

static inline void Sabata_RequestRestart(struct Sabata *actor)
{
    actor->requestedVariant = actor->base.actionPhase;
    actor->request = 1;
    actor->requestPhase = 0;
}

s32 sub_08249350(s32, s32);
s32 ActorMovement_CanReachTarget(struct Sabata *);
s32 Sabata_GetAttackActivity(struct Sabata *);
void Sabata_BeginCombatPhase(struct Sabata *, s32);
s32 Sabata_FindNearbyAttackPosition(struct Sabata *);
s32 ActorEffect_StepTurn(struct Sabata *, s32, s32, s32, s32);
s32 Path_PickRandomPoint(void *, u32);
void SabataImpact_FindNearbyPoint(struct Sabata *, struct ContactPosition *, s32);
s32 Sabata_TakeReachedTarget(struct Sabata *);
void ActorVariation_SelectRandomPair(struct Sabata *, struct ContactPosition *);
s32 SabataPosition_TestPath(struct Sabata *, struct ContactPosition *);
#endif
