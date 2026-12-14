#ifndef GUARD_SABATA_STATE_COMMANDS_H
#define GUARD_SABATA_STATE_COMMANDS_H
#include "global.h"
#include "bosses/sabata/sabata.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

s32 sub_08249350(s32, s32);
s32 ActorMovement_CanReachTarget(struct Sabata *);
s32 Sabata_GetAttackActivity(struct Sabata *);
s32 Sabata_FindNearbyAttackPosition(struct Sabata *);
s32 ActorEffect_StepTurn(struct Sabata *, s32, s32, s32, s32);
s32 Path_PickRandomPoint(void *, u32);
void SabataImpact_FindNearbyPoint(struct Sabata *, struct ContactPosition *, s32);
s32 Sabata_TakeReachedTarget(struct Sabata *);
void ActorVariation_SelectRandomPair(struct Sabata *, struct ContactPosition *);
s32 SabataPosition_TestPath(struct Sabata *, struct ContactPosition *);
#endif
