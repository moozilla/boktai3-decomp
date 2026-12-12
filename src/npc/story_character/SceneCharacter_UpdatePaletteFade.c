#include "npc/story_character/scene_character.h"
#include "engine/engine.h"

void Palette_InterpolateBanks(u16 *, u16 *, u16 *, s32, s32);

enum {
    FADE_SHIFT = 6,
    FADE_FRAMES = 1 << FADE_SHIFT
};

static inline u16 *paletteBank(u32 index)
{
    return (u16 *)(gPaletteBankData + (index << 5));
}

static inline void blendPalette(struct SceneNpc *actor, u16 *from, u16 *to, s32 frame,
                                s32 start)
{
    Palette_InterpolateBanks(actor->workPalette, from, to, frame - start, FADE_SHIFT);
}

s32 SceneCharacter_UpdatePaletteFade(void *context, struct SceneNpc *actor)
{
    s32 segmentStart = 0;
    struct SceneCharacterEffects *fade = &actor->effects;
    s32 counter = fade->fadeCounter;

    if (fade->fadeMode == 1) {
        blendPalette(actor, paletteBank(fade->bankA), paletteBank(fade->bankB), counter,
                     segmentStart);
        if (counter >= FADE_FRAMES - 1) {
            fade->fadeMode = 0;
        }
    } else if (fade->fadeMode == 2) {
        blendPalette(actor, paletteBank(fade->bankB), paletteBank(fade->bankA), counter,
                     segmentStart);
        if (counter >= FADE_FRAMES - 1) {
            fade->fadeMode = 0;
            fade->bankB = fade->bankA;
        }
    } else if (fade->fadeMode == 3) {
        if (counter >= 2 * FADE_FRAMES - 1) {
            fade->fadeCounter = counter = segmentStart;
        }
        if (counter < FADE_FRAMES) {
            blendPalette(actor, paletteBank(fade->bankB), paletteBank(fade->bankA), counter,
                         segmentStart);
        } else {
            segmentStart = FADE_FRAMES;
            blendPalette(actor, paletteBank(fade->bankA), paletteBank(fade->bankB), counter,
                         segmentStart);
        }
    }

    fade->fadeCounter++;
}
