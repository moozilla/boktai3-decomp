#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
#include "player/player.h"
#include "debug.h"

void SceneHud_RebuildPrimaryOptions(struct SceneHudState *p)
{
    s32 count = 0;
    s32 i;
    s32 j;
    struct SceneHudPrimaryOption *option;

    p->primarySelection = -1;
    if (p->actionOwner->actionMode != PLAYER_MODE_SABATA) {
        p->primarySelectionOutput = &gGameState->selectedEquipmentSlot;
        for (i = 0; i < 4; i++) {
            if (gGameState->equipmentIds[i] >= 0) {
                p->primaryOptions[count].value = i;
                p->primaryOptions[count].icon = gGameState->equipmentIds[i];
                if (i == *p->primarySelectionOutput)
                    p->primarySelection = count;
                count++;
            }
        }
    } else {
        p->primarySelectionOutput = &gGameState->abilityVariant;
        for (i = 0; i < 2; i++) {
            option = &p->primaryOptions[count];
            option->value = i;
            if (i == 0)
                option->icon = 4;
            else
                option->icon = 5;
            if (i == *p->primarySelectionOutput)
                p->primarySelection = count;
            count++;
        }
    }
    p->primaryVisible = count;
    for (; count < 4; count++) {
        p->primaryOptions[count].value = -1;
        p->primaryOptions[count].icon = -1;
    }
    for (i = 3; i >= 0; i--) {
        DEBUG_PRINT();
    }
    if ((gEngineFlags & 0x1000) && p->primarySelection < 0) {
        *p->primarySelectionOutput = p->primaryOptions[0].value;
        p->primarySelection = 0;
    }
    if (p->primaryVisible && p->primarySelection < 0) {
        for (i = 1; i < 4; i++) {
            s32 slot = (*p->primarySelectionOutput + i) & 3;
            if (*(gGameState->equipmentIds + slot) >= 0) {
                *p->primarySelectionOutput = (*p->primarySelectionOutput + i) & 3;
                for (j = 0; j < 4; j++) {
                    if (p->primaryOptions[j].value == *p->primarySelectionOutput)
                        p->primarySelection = j;
                }
                break;
            }
        }
    }
    p->primaryBlinkTimer = 0;
}
