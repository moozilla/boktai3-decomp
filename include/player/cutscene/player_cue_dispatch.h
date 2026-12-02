#ifndef GUARD_PLAYER_CUE_DISPATCH_H
#define GUARD_PLAYER_CUE_DISPATCH_H
#include "player/cutscene/player_cue_commands.h"
#include "script/demo_manager.h"

void PlayerCue_BeginAcknowledgement(struct Player *);
void PlayerCue_AcknowledgePendingTrigger(struct Player *);
s32 Div(s32, s32);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
s32 Player_ScaleLevelValue(u32, s32);
void Player_OnStateOneEvent(u32, u32, struct Player *);
u32 SunClock_GetPhase(void);
void Collider_SetContactMode(void *, u32);
#endif
