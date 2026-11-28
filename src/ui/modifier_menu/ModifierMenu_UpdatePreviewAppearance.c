#include "scene/actor/modifier_list.h"
#include "engine/video/palette_pulse.h"
#include "engine/video/render.h"
void PaletteFade_CycleMenuColors(struct CharacterPaletteCycle *);
void CharacterModel_UpdatePairedAnimations(struct CharacterPreviewModel *, s32);
void ModifierMenu_UpdatePreviewAppearance(struct ModifierMenu *menu)
{
    Palette_UpdateHighlightPulse(&menu->palette[12], &menu->colorCycle);
    if (menu->state != 1) {
        PaletteFade_CycleMenuColors(&menu->paletteCycle);
        CharacterModel_UpdatePairedAnimations(&menu->preview, 0);
    } else {
        s32 i;
        for (i = 17; i < 24; i++)
            gBgPaletteBuffer[i] = 0x73FF;
        gBgPaletteBuffer[25] = 0x73FF;
    }
}
