#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
#include "engine/engine.h"
// refreshes the three rotating rows of primary secondary and tertiary option icons plus their index markers

void PauseMenu_LoadAttributeIconFrame(void *, void *, s32);
void PauseMenu_LoadEquipmentIconFrame(void *, void *, s32);
void PauseMenu_LoadCategoryIconFrame(void *, void *, s32);
void PauseMenu_LoadIndexedIconKeyframe(void *, void *, s32);
s32 PauseMenu_GetSelectedListEntryType(void *);

static inline void show(struct AnimSprite *w)
{
    w->flags &= ~1;
}
static inline void hide(struct AnimSprite *w)
{
    w->flags |= 1;
}
static inline void hideWithMask(struct AnimSprite *w, u32 mask)
{
    w->flags |= mask;
}

void SceneHud_RefreshOptionIcons(struct SceneHudState *p)
{
    s32 showEquipment = 0;
    s32 i;
    s32 k;
    s32 icon;
    s32 n;
    struct AnimSprite *third;
    /* p advanced one sprite per slot: row->primaryWidgets[0] is primaryWidgets[i] */
    struct SceneHudState *row;
    u32 hidden;
    if ((u8)(p->actionOwner->actionMode - 1) > 1 || (gEngineFlags & 0x1000))
        showEquipment = 1;
    for (i = 0, hidden = 1, row = p, third = p->tertiaryWidgets; i < 3; i++) {
        n = p->primaryVisible;
        if (i < n) {
            k = i + p->primarySelection;
            if (k >= n)
                k -= n;
            icon = p->primaryOptions[k].icon;
            if ((u32)icon <= 11) {
                show(row->primaryWidgets);
                PauseMenu_LoadAttributeIconFrame(p, &p->primaryWidgets[i], icon);
            } else {
                hideWithMask(&p->primaryWidgets[i], hidden);
            }
        } else {
            hideWithMask(&p->primaryWidgets[i], hidden);
        }
        n = p->secondaryCount;
        if (i < n && showEquipment) {
            k = i + p->selection;
            if (k >= n)
                k -= n;
            show(&p->secondaryWidgets[i]);
            if (p->secondaryOptions[k].enabled)
                PauseMenu_LoadEquipmentIconFrame(p, &p->secondaryWidgets[i],
                                                 p->secondaryOptions[k].icon);
            else
                PauseMenu_LoadCategoryIconFrame(p, &p->secondaryWidgets[i],
                                                p->secondaryOptions[k].icon);
        } else {
            hideWithMask(&p->secondaryWidgets[i], hidden);
        }
        n = p->tertiaryVisible;
        if (i < n && showEquipment) {
            k = i + p->tertiarySelection;
            if (k >= n)
                k -= n;
            if (PauseMenu_GetSelectedListEntryType(p))
                show(third);
            else
                hideWithMask(third, hidden);
            Anim_LoadKeyframe(third, &p->motionResource, (u16)(p->tertiaryOptions[k].icon + 0xE7),
                              0);
        } else {
            hideWithMask(third, hidden);
        }
        row = (struct SceneHudState *)((u8 *)row + sizeof(struct AnimSprite));
        third++;
    }
    if (p->primaryVisible) {
        show(&p->extraWidgetsA[0]);
        PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsA[0], p->primarySelection);
        show(&p->extraWidgetsB[0]);
        PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsB[0], p->primaryVisible - 1);
        show(&p->extraWidgetsC[0]);
    } else {
        hide(&p->extraWidgetsA[0]);
        hide(&p->extraWidgetsB[0]);
        hide(&p->extraWidgetsC[0]);
    }
    show(&p->extraWidgetsA[1]);
    PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsA[1], p->tertiarySelection);
    show(&p->extraWidgetsB[1]);
    PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsB[1], p->tertiaryVisible - 1);
    show(&p->extraWidgetsC[1]);
    show(&p->extraWidgetsA[2]);
    PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsA[2], p->selection);
    show(&p->extraWidgetsB[2]);
    PauseMenu_LoadIndexedIconKeyframe(p, &p->extraWidgetsB[2], p->secondaryCount - 1);
    show(&p->extraWidgetsC[2]);
}
