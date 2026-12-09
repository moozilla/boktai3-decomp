#include "scene/actor/modifier_list.h"
#include "scene/areas/area_effect_link.h"
void ModifierMenu_HandleOverviewInput(struct ModifierMenu *);
void ModifierMenu_HandleSelectionInput(struct ModifierMenu *);
void ModifierMenu_HandleChangedInput(struct ModifierMenu *);
void ModifierMenu_IgnoreUpdate(struct ModifierMenu *);
static void (*const sModifierMenuStateHandlers[])(struct ModifierMenu *) = {
    ModifierMenu_HandleOverviewInput,
    ModifierMenu_HandleSelectionInput,
    ModifierMenu_HandleChangedInput,
    ModifierMenu_IgnoreUpdate,
};
void ModifierMenu_CloseScript(struct ModifierMenu *);
void ModifierMenu_ClearDisplay(struct ModifierMenu *);
void ModifierMenu_UpdatePreviewAppearance(struct ModifierMenu *);
void ModifierMenu_StopListTextPlayback(struct ModifierMenu *);
void ModifierMenu_ClearBackground(struct ModifierMenu *);
void ModifierMenu_DrawBackground(struct ModifierMenu *);
void ModifierMenu_UpdateHeaderObjects(struct ModifierMenu *);
void ModifierMenu_DrawStateContents(struct ModifierMenu *);
void ModifierMenu_RefreshTextLabels(struct ModifierMenu *);
void ModifierMenu_UpdateDescription(struct ModifierMenu *);
void ModifierMenu_RefreshPreviewModel(struct ModifierMenu *);
void ModifierMenu_UpdateCapacityFlash(struct ModifierMenu *);
void ModifierMenu_DrawClockAndValue(void);
static inline u8 actorInactive(void)
{
    struct ModifierMenuActor *actor = gLinkSession;
    if (!actor)
        return 0;
    if (!actor->active)
        return 1;
    return 0;
}
s32 ModifierMenu_UpdateTask(struct ModifierMenu *menu)
{
    if (actorInactive()) {
        Task_Kill(menu);
        return 0;
    }
    if (menu->state == 3) {
        if (menu->stateFrame > 33) {
            ModifierMenu_CloseScript(menu);
            ModifierMenu_ClearDisplay(menu);
            Task_Kill(menu);
            return 0;
        }
        ModifierMenu_UpdatePreviewAppearance(menu);
    } else {
        Callback_InvokeActor(menu, sModifierMenuStateHandlers[menu->state]);
        if (menu->dirtyFlags) {
            if (menu->dirtyFlags & 1)
                ModifierMenu_StopListTextPlayback(menu);
            if (menu->dirtyFlags & 2) {
                ModifierMenu_ClearBackground(menu);
                if (menu->dirtyFlags & 2)
                    ModifierMenu_DrawBackground(menu);
            }
            if (menu->dirtyFlags & 4)
                ModifierMenu_UpdateHeaderObjects(menu);
            if (menu->dirtyFlags & 8)
                ModifierMenu_DrawStateContents(menu);
            if (menu->dirtyFlags & 1)
                ModifierMenu_RefreshTextLabels(menu);
            if (menu->dirtyFlags & 16)
                ModifierMenu_UpdateDescription(menu);
            if (menu->dirtyFlags & 32)
                ModifierMenu_RefreshPreviewModel(menu);
        }
        ModifierMenu_UpdateCapacityFlash(menu);
        ModifierMenu_UpdatePreviewAppearance(menu);
        ModifierMenu_DrawClockAndValue();
        menu->dirtyFlags = 0;
    }
    menu->stateFrame++;
    return 0;
}
