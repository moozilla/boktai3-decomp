#ifndef GUARD_SABATA_STATE_COMMANDS_H
#define GUARD_SABATA_STATE_COMMANDS_H
#include "global.h"
#include "bosses/sabata/sabata.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

s32 sub_08249350(s32, s32);
s32 Sabata_CanSeePlayer(struct Sabata *);
s32 Sabata_GetHurtKind(struct Sabata *);
s32 Sabata_FindStimulus(struct Sabata *);
s32 Sabata_LookAround(struct Sabata *, s32, s32, s32, s32);
s32 Path_PickRandomPoint(void *, u32);
void Sabata_FindClearPointAround(struct Sabata *, struct ContactPosition *, s32);
s32 Sabata_TakeReachedTarget(struct Sabata *);
void Sabata_PickRandomPathPoint(struct Sabata *, struct ContactPosition *);
s32 Sabata_RouteTo(struct Sabata *, struct ContactPosition *);
#endif
