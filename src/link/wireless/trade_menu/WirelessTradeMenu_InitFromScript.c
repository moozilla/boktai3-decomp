#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "link/wireless/wireless_trade_menu.h"
int Script_GetKeywordValue(int, int);
int Script_SeekToKeyword(int);
void *Script_GetPc(void);
int Script_GetValue(void);
u8 *Equipment_GetDefinition(int);
void Inventory_SetEquipmentEntry(int, void *);
void GameState_SetUnlockSlot(int, int);
void SolarFruit_SetInventorySlot(int, int);
void Inventory_SetConsumableEntry(int, int);
void Inventory_ClearItemSlot(int);
void Inventory_ClearKeyItemSlot(int);
void WirelessExchange_ClearPeerCounts(struct WirelessGameExchange *, int);
void *Script_GetTextSourcePc(void);
int WirelessTradeMenu_InitFromScript(struct WirelessGameExchange *p)
{
    int i, j, r, index;
    u8 *item;

    gWirelessTradeMenu = p;
    p->completionScript = Script_GetKeywordValue('e', 0);
    p->resultsScript = Script_GetKeywordValue('r', 0);
    p->itemCount = 0;
    p->itemMask = 0;
    if (Script_SeekToKeyword('w')) {
        for (i = 0; i <= 15; i++) {
            if (Script_GetPc()) {
                p->items[i] = Script_GetValue();
                p->itemCount++;
            } else
                p->items[i] = 0;
        }
    } else {
        for (i = 0; i <= 15; i++)
            p->items[i] = 0;
    }
    if (p->itemCount) {
        r = (u8)gSceneEffectPalettePhase;
        for (i = 0; i < p->itemCount; i++) {
            item = Equipment_GetDefinition(p->items[i]);
            if (*item == 0)
                index = 0;
            else {
                index = r & 15;
                if (!index)
                    index = 1;
                while ((1 << index) & p->itemMask) {
                    index = r & 15;
                    if (!index)
                        index = 1;
                    r++;
                }
            }
            p->itemMask |= 1 << index;
            Inventory_SetEquipmentEntry(index, item);
            r += (u8)gRandomTable[gRandomIndex = (gRandomIndex + 1) & 1023];
        }
    }
    item = Equipment_GetDefinition(0);
    Inventory_SetEquipmentEntry(0, item);
    p->extraItemCount = 0;
    p->extraItemMask = 0;
    if (Script_SeekToKeyword('g')) {
        for (i = 0; i <= 7; i++) {
            if (Script_GetPc()) {
                p->extraItems[i] = Script_GetValue();
                p->extraItemCount++;
            } else
                p->extraItems[i] = 0;
        }
    } else {
        for (i = 0; i <= 7; i++)
            p->extraItems[i] = 0;
    }
    if (p->extraItemCount) {
        r = (u8)gSceneEffectPalettePhase;
        for (i = 0; i < p->extraItemCount; i++) {
            if (p->extraItems[i] == 1)
                index = 0;
            else {
                index = r & 7;
                if (!index)
                    index = 1;
                while ((1 << index) & p->extraItemMask) {
                    index = r & 7;
                    if (!index)
                        index = 1;
                    r++;
                }
            }
            p->extraItemMask |= 1 << index;
            GameState_SetUnlockSlot(index, p->extraItems[i]);
            r += (u8)gRandomTable[gRandomIndex = (gRandomIndex + 1) & 1023];
        }
    }
    GameState_SetUnlockSlot(0, 1);
    SolarFruit_SetInventorySlot(0, 0);
    for (i = 1; i <= 7; i++)
        SolarFruit_SetInventorySlot(i, -1);
    for (i = 0; i <= 3; i++)
        *(gGameState->party + i) = -1;
    for (i = 0; i <= 15; i++)
        Inventory_SetConsumableEntry(i, -1);
    for (i = 0; i <= 15; i++)
        Inventory_ClearItemSlot(i);
    for (i = 0; i <= 15; i++)
        Inventory_ClearKeyItemSlot(i);
    p->equipmentMask = 0xFCF;
    p->unk18 = 0;
    p->roundTimeLeft = 0;
    p->roundCount = 0;
    p->exchangeFlags = 0;
    p->unk2B = 0;
    p->readyToSend = 0;
    p->playerDefeated = 0;
    p->selectionReady = 0;
    p->equipmentMode = WIRELESS_FORM_NONE;
    p->enabled = 1;
    p->state = WIRELESS_MENU_IDLE;
    p->entered = 1;
    p->timer = 0;
    for (i = 0; i <= 1; i++) {
        struct WirelessGamePeerStats *s = &(&p->local)[i];
        // The ROM indexes counts by i here, so only counts[0] of local and counts[1] of
        // remote are cleared.
        for (j = 0; j <= 3; j++)
            s->counts[i] = 0;
        s->playerHealthPercent = 100;
        s->opponentHealthPercent = 100;
        s->itemMode = 0;
        s->result = 0;
        s->elapsed = 0;
    }
    for (i = 0; i <= 3; i++)
        p->queuedCounts[i] = 0;
    WirelessExchange_ClearPeerCounts(p, 0);
    WirelessExchange_ClearPeerCounts(p, 1);
    if (!Script_SeekToKeyword('s'))
        return -1;
    p->textScript = Script_GetTextSourcePc();
    if (!p->textScript)
        return -1;
    p->total = 0;
    p->initialWeight = Script_GetKeywordValue('M', 11);
    if (Script_SeekToKeyword('p')) {
        u16 *w = p->weights;
        for (i = 0; i <= 3; i++)
            *w++ = Script_GetValue();
        return 0;
    }
    return -1;
}
