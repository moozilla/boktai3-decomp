#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
void PauseMenu_LoadAttributeIconFrame(void *, void *, s32);
void PauseMenu_LoadEquipmentIconFrame(void *, void *, s32);
void PauseMenu_LoadCategoryIconFrame(void *, void *, s32);
void PauseMenu_LoadStatusIconFrame(void *, void *, s32);
void PauseMenu_LoadFixedIconKeyframe(void *, void *);
void PauseMenu_LoadEmptySlotFrame(void *, void *);

static inline void show(struct AnimSprite *w)
{
    w->flags &= ~1;
}
static inline void hide(struct AnimSprite *w)
{
    w->flags |= 1;
}
void PauseMenu_UpdateSelectedEquipmentIcons(struct SceneHudState *p)
{
    struct Player *owner = p->actionOwner;
    s32 i;
    if (owner->actionMode == PLAYER_MODE_SABATA) {
        PauseMenu_LoadAttributeIconFrame(p, p->primaryWidgets, 4);
        show(p->secondaryWidgets);
        PauseMenu_LoadEquipmentIconFrame(p, p->secondaryWidgets, 13);
        show(p->tertiaryWidgets);
        PauseMenu_LoadStatusIconFrame(p, p->tertiaryWidgets, 8);
        return;
    }
    if (owner->historyDirectionMode == 1) {
        if (owner->actionMode == PLAYER_MODE_SOL_TRANCE)
            PauseMenu_LoadAttributeIconFrame(p, p->primaryWidgets, 1);
        else if (owner->actionMode == PLAYER_MODE_DARK_TRANCE)
            PauseMenu_LoadAttributeIconFrame(p, p->primaryWidgets, 2);
    } else if (owner->actionRequest.kind >= 0) {
        s8 *icon = (s8 *)p + p->primarySelection * 4 + 0xC79;
        if (*icon > 5) {
            PauseMenu_LoadAttributeIconFrame(p, p->primaryWidgets, *icon);
        } else if (!owner->actionRequest.enabled || owner->actionRequest.blocked) {
            if (p->primaryBlinkTimer == 0)
                PauseMenu_LoadFixedIconKeyframe(p, p->primaryWidgets);
            else if (p->primaryBlinkTimer == 30)
                PauseMenu_LoadAttributeIconFrame(p, p->primaryWidgets, *icon);
            if (++p->primaryBlinkTimer > 59)
                p->primaryBlinkTimer = 0;
        } else if (owner->actionRequest.latched) {
            if (++p->actionTransferDelay & 1)
                PauseMenu_LoadAttributeIconFrame(p, p->primaryWidgets,
                                                 p->primaryOptions[p->primarySelection].icon);
            else
                PauseMenu_LoadEmptySlotFrame(p, p->primaryWidgets);
        } else {
            PauseMenu_LoadAttributeIconFrame(p, p->primaryWidgets, *icon);
        }
    }
    if (p->callbackBurstTimer) {
        PauseMenu_LoadEmptySlotFrame(p, p->secondaryWidgets);
        p->callbackBurstTimer--;
        return;
    }
    if ((u8)(p->actionOwner->actionMode - 1) <= 1) {
        hide(p->secondaryWidgets);
        hide(p->tertiaryWidgets);
        return;
    }
    if (p->secondaryOptions[p->selection].enabled) {
        PauseMenu_LoadEquipmentIconFrame(p, p->secondaryWidgets,
                                         p->secondaryOptions[p->selection].icon);
        show(p->secondaryWidgets);
        show(p->tertiaryWidgets);
        PauseMenu_LoadStatusIconFrame(p, p->tertiaryWidgets,
                                      p->tertiaryOptions[p->tertiarySelection].icon);
        for (i = 1; i < 3; i++)
            p->tertiaryWidgets[i].flags |= 1;
    } else {
        PauseMenu_LoadCategoryIconFrame(p, p->secondaryWidgets,
                                        p->secondaryOptions[p->selection].icon);
        show(p->secondaryWidgets);
        hide(p->tertiaryWidgets);
    }
}
