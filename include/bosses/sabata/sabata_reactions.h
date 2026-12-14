#ifndef GUARD_SABATA_REACTIONS_H
#define GUARD_SABATA_REACTIONS_H
#include "engine/engine.h"
#include "bosses/sabata/sabata.h"
#include "engine/ram.h"

void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
s32 Callback_InvokeActor(void *, void *);
void SceneActors_RunFirstEventScript(void *, void *);
void SceneActors_RunSecondEventScript(void *, void *);
void SceneSteeringActor_RequestRemovalAll(void);
void Sound_PlaySong(u32);
s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);
void Anim_SetFrameDurationScale(void *, u32);
void SabataMove_Stand(void *);
s32 Sabata_RouteTo(void *, void *);
s32 Sabata_RouteToPlayer(void *);
int Math_Atan2(int, int);
u8 *TerrainModifiers_FindCellOverride(u32, int);
void Sabata_ShowEmote(void *, s32);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, s32, s32, s32);
void Sabata_SpawnBobbingFormation(void *);
void Sabata_PlaceSpinEffect(void *, void *, u32);
void SceneSteeringActor_LaunchBobbingTowardTarget(void *, s32, s32);
void ProximityVolume_SetPosition(void *, void *);
void Sabata_SetChargePoint(void *);
void Sabata_SpawnChargeParticle(void *, void *);
void Sound_StopSong(u32);
void Sabata_ResetPalette(void *);
#endif
