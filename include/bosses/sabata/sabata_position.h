#ifndef GUARD_SABATA_POSITION_H
#define GUARD_SABATA_POSITION_H
#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
u8 Terrain_IsSegmentBelowHeightLimit(void *, void *, u32, u32);
s32 Sabata_CanSeePlayer(struct Sabata *);
s32 Mod(s32, s32);
s32 Path_GetPointPositionById(u16 *, u32, u32);
s32 Sabata_RouteTo(struct Sabata *, struct ContactPosition *);
#endif
