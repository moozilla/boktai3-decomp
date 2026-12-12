#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
#include "player/player.h"
#include "gba/io_reg.h"

/* Cap of the account balance. */
#define BALANCE_MAX 9999
/* Cursor keyframes: at rest, and the first of the pressed up and down frames. */
#define QUANTITY_ARROW_IDLE    0x12
#define QUANTITY_ARROW_UP      0x13
#define QUANTITY_ARROW_DOWN    0x16
#define BALANCE_WARNING_FRAMES 60

void StatusPanel_UpdateGaugePosition(struct SceneHudState *);
void StatusPanel_DrawProjectedBalance(struct SceneHudState *);
void PauseMenu_RefreshPriceDigits(struct SceneHudState *);
s32 StatusPanel_GetDirectionAxis(u8);
s32 MessageWindow_ShowMessage(s32);
void AnimData_SelectPaletteBank(void *, int);

void PauseMenu_UpdateQuantityInput(struct SceneHudState *p)
{
    s32 bank, frame, i;

    if ((gPadState[0].held & DPAD_LEFT) &&
        gGameState->menuRewardBalance + (p->valueRate + 1) * p->selectedQuantity <= BALANCE_MAX &&
        p->actionOwner->energy + p->valueRate < p->actionOwner->maxEnergy) {
        p->valueRate++;
        Sound_PlaySong(0x37D);
        StatusPanel_UpdateGaugePosition(p);
        StatusPanel_DrawProjectedBalance(p);
        PauseMenu_RefreshPriceDigits(p);
        p->quantityArrowFrame = QUANTITY_ARROW_UP;
        bank = StatusPanel_GetDirectionAxis(p->quantityArrowTimer);
        frame = p->quantityArrowFrame + bank;
        if (++p->quantityArrowTimer >= 16)
            p->quantityArrowTimer = 0;
    } else if ((gPadState[0].held & DPAD_RIGHT) && p->valueRate) {
        p->valueRate--;
        Sound_PlaySong(0x37D);
        StatusPanel_UpdateGaugePosition(p);
        StatusPanel_DrawProjectedBalance(p);
        PauseMenu_RefreshPriceDigits(p);
        p->quantityArrowFrame = QUANTITY_ARROW_DOWN;
        bank = StatusPanel_GetDirectionAxis(p->quantityArrowTimer);
        frame = p->quantityArrowFrame + bank;
        if (p->balanceLimitTimer)
            p->balanceLimitTimer = 1;
        if (++p->quantityArrowTimer >= 16)
            p->quantityArrowTimer = 0;
    } else if (p->quantityArrowTimer) {
        bank = StatusPanel_GetDirectionAxis(p->quantityArrowTimer);
        frame = p->quantityArrowFrame + bank;
        if (++p->quantityArrowTimer >= 16)
            p->quantityArrowTimer = 0;
    } else {
        bank = 0;
        frame = QUANTITY_ARROW_IDLE;
    }
    if ((gPadState[0].held & DPAD_LEFT) &&
        gGameState->menuRewardBalance + (p->valueRate + 1) * p->selectedQuantity > BALANCE_MAX)
        p->balanceLimitTimer = BALANCE_WARNING_FRAMES;
    if (p->balanceLimitTimer) {
        if (--p->balanceLimitTimer == 0) {
            PauseMenu_RefreshPriceDigits(p);
            MessageWindow_ShowMessage(4);
            p->balanceLimitShown = 0;
        } else {
            p->accountRateIcon.flags |= 1;
            for (i = 0; i < 4; i++) {
                p->accountValueDigits[i].flags |= 1;
                p->accountTotalDigits[i].flags |= 1;
            }
            if (!p->balanceLimitShown) {
                MessageWindow_ShowMessage(6);
                p->balanceLimitShown = 1;
            }
        }
    }
    Anim_LoadKeyframe(&p->accountCursor, &p->accountResource, (u16)frame, 1);
    AnimData_SelectPaletteBank(p->cursorPalette, bank + 0x1B4);
}
