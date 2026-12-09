#ifndef GUARD_PLAYER_SCRIPT_H
#define GUARD_PLAYER_SCRIPT_H
#include "engine/engine.h"
#include "player/player.h"
struct PlayerScriptItem {
    u16 unknown0, actionKind, unknown4, valueA, valueB;
    u8 unknownA[6];
};
struct PlayerScriptPackedPoint {
    u32 x : 16, y : 16, z : 16, pad : 16;
};
#define SCRIPT_ITEM_ACTION_HEAL 1
#define SCRIPT_ITEM_ACTION_STATUS 5
#define SCRIPT_ITEM_FLASH_DURATION 48
extern const struct PlayerScriptItem gItemActionDefinitions[];
extern const u16 gPlayerScriptSlotValues[];
s32 Script_GetActorIndex(void);
s32 Script_ReadPositionOption(struct SceneVec *);
void CellObject_Init(void *, void *);
void ActorSequence_Begin(struct Player *, s32, s32);
void Player_StopActionSounds(struct Player *);
s32 Player_IsActiveInLocomotionState(struct Player *);
void Player_AddExperience(s32);
s32 Div(s32, s32);
void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, s32);
void Player_AddEventFlags(struct Player *, s32);
u32 Player_GetEventFlags(struct Player *, u32);
u8 Player_IsEnchantmentAvailable(struct Player *, s32);
void Player_EmitQueuedEffects(struct Player *);
void Player_StartStatusTimer(struct Player *, s32, s32);
void Player_ClearStateTimer(struct Player *, s32);
void Player_EnterKindFour(struct Player *);
void Player_UpdateFacingSide(struct Player *);
#endif
