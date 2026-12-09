#include "global.h"
#include "engine/ram.h"
#include "ui/dialogue/text_state.h"
static const s16 sTextVoiceGlyphSongs[] = {261, 262};
void Sound_PlaySong(int);
void TextState_PlayGlyphSound(struct MessagePlaybackState *state, int glyph)
{
    if (state->skip)
        return;
    if (state->busy)
        return;
    if ((state->characterDelay <= 1 || state->instant) && state->toggle)
        goto clear;
    if (glyph && glyph != gSilentGlyph)
        Sound_PlaySong(sTextVoiceGlyphSongs[state->voice]);
    if (state->toggle) {
    clear:
        state->toggle = 0;
    } else {
        state->toggle++;
    }
}
