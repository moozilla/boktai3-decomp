#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

void Hud_LoadConditionalPaletteRows(void *);
void SceneHud_RebuildSecondaryOptions(void *);
void SceneHud_UpdateSecondaryWidgets(void *);
void SceneHud_RebuildPrimaryOptions(void *);
void PauseMenu_RefreshEquipmentSlotIcons(void *);
void SceneHud_RefreshOptionIcons(void *);
u32 WirelessGame_IsItemToggleEnabled(void);
s32 Anim_LoadKeyframe(void *, void *, u32, u32);
void Hud_DrawEnergyMeter(void *, s32, s32, s32, s32, s32, s32);
void Sound_PlaySong(u32);
void Hud_SetUpdateCallback(void *, void (*)(void));
void SceneHud_UpdateOptionControls(void);
void SceneHud_EnterOptionControls(void)
{
    struct SceneHudState *p = gFieldHud;
    if (p) {
        Hud_LoadConditionalPaletteRows(p);
        SceneHud_RebuildSecondaryOptions(p);
        SceneHud_UpdateSecondaryWidgets(p);
        SceneHud_RebuildPrimaryOptions(p);
        PauseMenu_RefreshEquipmentSlotIcons(p);
        SceneHud_RefreshOptionIcons(p);
        p->auxiliaryToggle = 0;
        if (WirelessGame_IsItemToggleEnabled()) {
            struct SceneHudControlAnimation *box = &p->controlAnimation;
            box->flags &= ~1;
            Anim_LoadKeyframe(box, &p->controlAnimationResource, 0x1C, 1);
        }
        p->actionOwner->currentStatB = p->actionOwner->maximumStatB;
        Hud_DrawEnergyMeter(p, 0, 4, 2, p->actionOwner->currentStatB, p->actionOwner->maximumStatB,
                            1);
        Sound_PlaySong(0x10C);
        p->pulseFrame = 0;
        Hud_SetUpdateCallback(p, SceneHud_UpdateOptionControls);
    }
}
