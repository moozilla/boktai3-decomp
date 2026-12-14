#include "npc/story_character/scene_character.h"
#include "engine/engine.h"
s32 Mod(s32, s32);
void Palette_InterpolateBanks(void *dst, void *from, void *to, s32 t, s32 shift);
/* Copy the 0x680 palette bank in, then pulse between it and the 0x2DE0 bank. */
void SceneCharacter_UpdateAlternatePalettePulse(void *context, struct SceneActor *actor)
{
    s32 t;
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        CpuSet(gPaletteBankData + SCENE_CHARACTER_PULSE_BASE_BANK * 32, actor->workPalette, 0x04000008);
        actor->animationPhase = 0;
        actor->stateFrame = 0;
        actor->finished = 1;
    }
    t = Mod(actor->stateFrame, 128);
    if (t <= 64) {
        u8 *from = gPaletteBankData + SCENE_CHARACTER_PULSE_BASE_BANK * 32, *to = gPaletteBankData + SCENE_CHARACTER_PULSE_ALTERNATE_BANK * 32;
        Palette_InterpolateBanks(actor->workPalette, from, to, t, 6);
    } else {
        u8 *from = gPaletteBankData + SCENE_CHARACTER_PULSE_ALTERNATE_BANK * 32, *to = gPaletteBankData + SCENE_CHARACTER_PULSE_BASE_BANK * 32;
        Palette_InterpolateBanks(actor->workPalette, from, to, t - 64, 6);
    }
}
