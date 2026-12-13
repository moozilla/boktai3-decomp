#include "scene/actor/modifier_list.h"

struct ModifierCapacityInfo {
    u8 id, kind, unknown2, capacity;
    u16 value;
};
s32 ModifierMenu_ClampSourceId(u32, s32);
s32 StateFlags_GetCategoryBit(s32, s32);
s32 GameFlag_FindFirstSetIndex(s32, s32);
s32 ScriptRecord_FindByteModifier(struct ModifierCapacityInfo *, s32);
extern u8 gModifierMenuCategoryCounts[];
void ModifierMenu_ValidateSavedSelection(struct ModifierMenu *menu)
{
    struct ModifierCapacityInfo info;
    u32 mask;
    s32 i;
    s32 count;
    s32 capacity;
    GameState_WriteS16(&gGameState->bikeParts[BIKE_FRONT],
                       ModifierMenu_ClampSourceId(0, gGameState->bikeParts[BIKE_FRONT]));
    GameState_WriteS16(&gGameState->bikeParts[BIKE_BODY],
                       ModifierMenu_ClampSourceId(1, gGameState->bikeParts[BIKE_BODY]));
    GameState_WriteS16(&gGameState->bikeParts[BIKE_TIRE],
                       ModifierMenu_ClampSourceId(2, gGameState->bikeParts[BIKE_TIRE]));
    GameState_WriteS16(&gGameState->bikeColor,
                       ModifierMenu_ClampSourceId(5, gGameState->bikeColor));
    if (!StateFlags_GetCategoryBit(0, gGameState->bikeParts[BIKE_FRONT]))
        GameState_WriteS16(&gGameState->bikeParts[BIKE_FRONT], GameFlag_FindFirstSetIndex(0, 6));
    if (!StateFlags_GetCategoryBit(1, gGameState->bikeParts[BIKE_BODY]))
        GameState_WriteS16(&gGameState->bikeParts[BIKE_BODY], GameFlag_FindFirstSetIndex(1, 6));
    if (!StateFlags_GetCategoryBit(2, gGameState->bikeParts[BIKE_TIRE]))
        GameState_WriteS16(&gGameState->bikeParts[BIKE_TIRE], GameFlag_FindFirstSetIndex(2, 6));
    if (!StateFlags_GetCategoryBit(3, gGameState->bikeParts[BIKE_SPECIAL]))
        GameState_Store(bikeParts[BIKE_SPECIAL], -1);
    ScriptRecord_FindByteModifier(&info, gGameState->bikeParts[BIKE_BODY]);
    capacity = info.capacity;
    mask = 0;
    for (i = 0; i < 4; i++) {
        if ((*(gGameState->bikeOptions + i) >= 0) &&
            StateFlags_GetCategoryBit(4, *(gGameState->bikeOptions + i)))
            mask |= 1 << *(gGameState->bikeOptions + i);
    }

    for (i = 0; i < 4; i++)
        *(gGameState->bikeOptions + i) = -1;

    count = 0;
    for (i = 0; i < 32; i++) {
        if (mask & (1 << i)) {
            *(gGameState->bikeOptions + count) = i;
            count++;
            if (count >= capacity)
                break;
        }
    }
    if (!StateFlags_GetCategoryBit(5, gGameState->bikeColor))
        GameState_WriteS16(&gGameState->bikeColor,
                           GameFlag_FindFirstSetIndex(5, gModifierMenuCategoryCounts[2] * 6));
}

/* Number of categories in each menu mode (.data). */
u8 gModifierMenuCategoryCounts[] = {4, 4, 2, 0};
