#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
struct PlayerEquipmentReference {
    u8 index;
    u8 unknown1[11];
    u8 slot;
};
void PlayerAction_RefreshFlagState(u32, void *, s32);
s32 Player_CalculateActionStat(s32, struct PlayerStatModifierContext *, s32);
s32 Player_GetSpecialAttackPower(s32, s32);
void ActionRecord_CopyFromEntry(const void *, void *);
void Player_BuildActionModifiers(struct Player *, struct PlayerStatModifierContext *, const void *);
s32 Player_EvaluateItemStatA(struct PlayerActionEntry *item,
                             struct PlayerEquipmentReference *reference)
{
    s32 equipment[4];
    s16 stats[8];
    struct PlayerStatModifierContext context;
    struct PlayerActionDescriptor descriptor;
    s32 index;
    s32 i;
    s32 value;
    if (item->kind == 0x30)
        return Player_GetSpecialAttackPower(0, 0x30);
    index = reference->index;
    for (i = 0; i < 4; i++)
        equipment[i] = gGameState->party[i];
    if (reference)
        equipment[reference->slot] = index;
    PlayerAction_RefreshFlagState(0, stats, index);
    ActionRecord_CopyFromEntry(item, &descriptor);
    Player_BuildActionModifiers(0, &context, &descriptor);
    value = (s16)gGameState->baseStats[2] + (s16)gGameState->statBonuses[2] + stats[5];
    context.statBOverrideEnabled = 0;
    context.actionEntry = item;
    return Player_CalculateActionStat(0, &context, value);
}
