#include "ui/dialogue/message_window.h"
#include "global.h"
#include "ui/dialogue/text_state.h"
#include "system/game_state/game_state.h"

int Text_ComparePrefix(const u8 *, const u8 *, int);

const u8 *TextState_ParseTagValue(struct MessagePlaybackState *, const u8 *);

int Text_ParseDecimal(const u8 *, int);

void TextState_PushStream(struct MessagePlaybackState *, int);

void TextState_PlayGlyphSound(struct MessagePlaybackState *, int);

void Text_FormatDecimal(u8 *, int);

const u8 *Text_FindChar(const u8 *, u8);

const u8 *PlayerName_GetBuffer(void);

const u8 *GameState_GetBikeName(void);

int TextState_GetPairSpeakerLabel(void);

int TextState_GetPlayerSpeakerLabel(void);

const u8 *TextState_ProcessTag(struct MessagePlaybackState *state, const u8 *tag)
{
    const u8 *end = tag;
    int result;

    if (*tag != '/') {
        if (!Text_ComparePrefix(tag, "WEIGHT", 6)) {
            state->palette = 1;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, "NONSEL", 6)) {
            state->palette = 2;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, "UVMOJI", 6)) {
            state->palette = 2;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, "WAIT", 4)) {
            end = TextState_ParseTagValue(state, tag);
            if (state->tag.hasValue && state->tag.length)
                state->characterDelay = Text_ParseDecimal(state->tag.value, state->tag.length);
            else {
                int delay = (s16)gGameState->textDelay;

                state->characterDelay = delay;
            }
        } else if (!Text_ComparePrefix(tag, "PROC", 4)) {
            int choice;

            end = TextState_ParseTagValue(state, tag);
            if (state->tag.hasValue && state->tag.length)
                choice = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                choice = 0;
            state->selectedChoices[state->selectedCount] = choice;
            state->selectedCount++;
        } else if (!Text_ComparePrefix(tag, "NAME", 4)) {
            state->streams[0] = PlayerName_GetBuffer();
            TextState_PushStream(state, 1);
            end = Text_FindChar(tag, '>');
            state->hold = 1;
        } else if (!Text_ComparePrefix(tag, "BIKE", 4)) {
            state->streams[3] = GameState_GetBikeName();
            TextState_PushStream(state, 4);
            end = Text_FindChar(tag, '>');
            state->hold = 1;
        } else if (!Text_ComparePrefix(tag, "LABEL", 5)) {
            const u8 *name;
            int speaker;

            end = TextState_ParseTagValue(state, tag);
            if (!state->tag.hasValue || !state->tag.length) {
                speaker = 255;
            } else {
                name = state->tag.value;
                if (!Text_ComparePrefix(name, "NONE", 4))
                    speaker = 255;
                else if ((speaker = Text_ComparePrefix(name, "R_DJANGO", 8)) &&
                         (speaker = Text_ComparePrefix(name, "B_DJANGO", 8)) &&
                         (speaker = Text_ComparePrefix(name, "W_DJANGO", 8))) {
                    if (!Text_ComparePrefix(name, "OTENKO", 6))
                        speaker = 3;
                    else if (!Text_ComparePrefix(name, "SABATA_B", 8))
                        speaker = 5;
                    else if (!Text_ComparePrefix(name, "SABATA", 6))
                        speaker = 4;
                    else if (!Text_ComparePrefix(name, "SMITH", 5))
                        speaker = 6;
                    else if (!Text_ComparePrefix(name, "RITA", 4))
                        speaker = 7;
                    else if (!Text_ComparePrefix(name, "ZAJI", 4))
                        speaker = 8;
                    else if (!Text_ComparePrefix(name, "SUMIRE", 6))
                        speaker = 9;
                    else if (!Text_ComparePrefix(name, "KURO", 4))
                        speaker = 10;
                    else if (!Text_ComparePrefix(name, "KID", 3))
                        speaker = 11;
                    else if (!Text_ComparePrefix(name, "SHAIAN", 6))
                        speaker = 12;
                    else if (!Text_ComparePrefix(name, "LADY", 4))
                        speaker = 13;
                    else if (!Text_ComparePrefix(name, "COFFIN", 6))
                        speaker = 14;
                    else if (!Text_ComparePrefix(name, "CLOCK", 5))
                        speaker = 15;
                    else if (!Text_ComparePrefix(name, "PEOPLE1", 7))
                        speaker = 16;
                    else if (!Text_ComparePrefix(name, "PEOPLE2", 7))
                        speaker = 17;
                    else if (!Text_ComparePrefix(name, "PEOPLE3", 7))
                        speaker = 18;
                    else if (!Text_ComparePrefix(name, "HAKUSYAKU", 9))
                        speaker = 19;
                    else if (!Text_ComparePrefix(name, "FRES", 4))
                        speaker = 20;
                    else if (!Text_ComparePrefix(name, "NEEZ", 4))
                        speaker = 21;
                    else if (!Text_ComparePrefix(name, "RATA", 4))
                        speaker = 22;
                    else if (!Text_ComparePrefix(name, "KARMIRA", 7))
                        speaker = 23;
                    else if (!Text_ComparePrefix(name, "COACH", 9))
                        speaker = 24;
                    else if (!Text_ComparePrefix(name, "ROCKMAN", 7))
                        speaker = 25;
                    else if (!Text_ComparePrefix(name, "TRINITY", 7))
                        speaker = 26;
                    else if (!Text_ComparePrefix(name, "HATENA", 6))
                        speaker = 27;
                    else {
                        result = (int)name;
                        if (!Text_ComparePrefix((const u8 *)result, "GARIGARIKUN", 11))
                            speaker = 30;
                        else if (!Text_ComparePrefix((const u8 *)result, "FUTARI", 6))
                            speaker = TextState_GetPairSpeakerLabel();
                        else {
                            result = 0;
                            if (!Text_ComparePrefix(name, "PLAYER", 6))
                                speaker = TextState_GetPlayerSpeakerLabel();
                            else
                                speaker = 255;
                        }
                    }
                }
            }
            {
                s8 *selection = &state->speaker;

                *selection = speaker;
            }
            state->busy = 1;
            state->defaultDelay = state->characterDelay;
            state->characterDelay = 0;
            end = Text_FindChar(end, '>');
        } else if (!Text_ComparePrefix(tag, "FACEOFF", 7)) {
            state->speaker = -1;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, "LOCK", 4)) {
            int value;

            end = TextState_ParseTagValue(state, end);
            if (state->tag.hasValue && state->tag.length)
                value = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                value = 0;
            state->frame = value;
        } else if (!Text_ComparePrefix(tag, "EXTEND", 6)) {
            int value;

            end = TextState_ParseTagValue(state, end);
            if (state->tag.hasValue && state->tag.length)
                value = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                value = 0;
            state->streams[2] = state->strings[value];
            TextState_PushStream(state, 3);
            end = Text_FindChar(end, '>');
            state->hold = 1;
        } else if (!Text_ComparePrefix(tag, "SOUND", 5)) {
            int value;

            end = TextState_ParseTagValue(state, end);
            if (state->tag.hasValue && state->tag.length)
                value = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                value = 221;
            Sound_PlaySong(value);
        } else if (!Text_ComparePrefix(tag, "VAR", 3)) {
            int number;
            u8 *buffer;

            end = TextState_ParseTagValue(state, end);
            if (state->tag.hasValue && state->tag.length)
                number = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                number = 0;
            buffer = state->tag.number;
            Text_FormatDecimal(buffer, state->numbers[number]);
            state->streams[1] = buffer;
            TextState_PushStream(state, 2);
            end = Text_FindChar(end, '>');
            state->hold = 1;
        } else if (!(result = Text_ComparePrefix(tag, "MOJISE", 6))) {
            const u8 *name;

            end = TextState_ParseTagValue(state, end);
            name = state->tag.value;
            if (!Text_ComparePrefix(name, "MOJISE_SYSTEM", 13))
                state->voice = 0;
            else if (!Text_ComparePrefix(name, "MOJISE_TALK", 11))
                state->voice = 1;
            else
                state->voice = 0;
        } else if (!Text_ComparePrefix(tag, "END", 3)) {
            state->streams[0] = PlayerName_GetBuffer();
            end = Text_FindChar(end, '>');
            state->complete = 1;
        } else if (!Text_ComparePrefix(tag, "PAREN", 5)) {
            if (state->unknown10) {
                TextState_PlayGlyphSound(state, '[');
                TextState_DrawNarrowGlyph(state, ';');
            }
            end = Text_FindChar(end, '>');
        } else if (!Text_ComparePrefix(tag, "ALTER", 5)) {
            state->palette = 1;
            end = Text_FindChar(end, '>');
        }
    } else if (!Text_ComparePrefix(tag, "/WEIGHT", 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, "/NONSEL", 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, "/UVMOJI", 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, "/LABEL", 6)) {
        state->busy = 0;
        state->characterDelay = state->defaultDelay;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, "/PAREN", 5)) {
        if (state->unknown10) {
            TextState_PlayGlyphSound(state, ']');
            TextState_DrawNarrowGlyph(state, '=');
        }
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, "/ALTER", 6)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    }
    if (!state->pauseOnTags)
        state->hold = 1;
    if (state->hold)
        end++;
    tag = end;
    return tag;
}

const u8 *TextState_ProcessTag(struct MessagePlaybackState *, const u8 *);

u16 Text_DecodeGlyphEscape(const u8 *);

int TextState_DrawNarrowGlyph(struct MessagePlaybackState *, u32);

int TextState_DrawWideGlyph(struct MessagePlaybackState *, u32);

int TextState_AdvanceCursor(struct MessagePlaybackState *, int);

void TextState_AdvanceLine(struct MessagePlaybackState *);

u32 Text_GetWideGlyphCount(void);

const u8 *TextState_RenderNextGlyph(struct MessagePlaybackState *state, const u8 *text)
{
    u16 glyph;
    u32 c;

    for (;;) {
        c = *text;
        c <<= 24;
        if ((s32)c >= 0) {
            c >>= 24;
            if (!c)
                break;
            if (c == '<') {
                text++;
                if (!*text)
                    break;
                text = TextState_ProcessTag(state, text);
                if (state->hold || !*text)
                    return text;
            } else if (*text == '\n') {
                TextState_AdvanceLine(state);
            } else if (*text == 0x1F) {
                u32 code = (u16)Text_DecodeGlyphEscape(text);

                if (code == 0xFFFF) {
                    glyph = *text - ' ';
                    TextState_DrawNarrowGlyph(state, glyph);
                } else if (code & 0xFF00) {
                    code &= 0x7FFF;
                    TextState_DrawWideGlyph(state, code);
                } else {
                    TextState_DrawNarrowGlyph(state, code);
                }
                text += 2;
                return text;
            } else {
                glyph = *text - ' ';
                TextState_DrawNarrowGlyph(state, glyph);
                text++;
                return text;
            }
        } else {
            u32 high = *text & 0x7F;
            u32 low;

            text++;
            low = *text;
            glyph = (high << 8) | low;
            if (glyph >= Text_GetWideGlyphCount())
                TextState_AdvanceCursor(state, 1);
            else
                TextState_DrawWideGlyph(state, glyph);
            text++;
            return text;
        }
        text++;
    }
    return text;
}

const u8 *TextState_RenderNextGlyph(struct MessagePlaybackState *, const u8 *);

void TextState_PopStream(struct MessagePlaybackState *);

int TextState_StepPlayback(struct MessagePlaybackState *state)
{
    const u8 *text;

    state->hold = 0;
    switch (state->stream) {
        case 0:
            text = TextState_RenderNextGlyph(state, state->pc);
            state->pc = text;
            if (state->complete || (!state->stream && !*text))
                return 1;
            break;
        case 1:
            text = TextState_RenderNextGlyph(state, state->streams[0]);
            state->streams[0] = text;
            if (state->stream == 1 && !*text) {
                TextState_PopStream(state);
                if (!state->stream && (state->complete || !*state->pc))
                    return 1;
            }
            break;
        case 2:
            text = TextState_RenderNextGlyph(state, state->streams[1]);
            state->streams[1] = text;
            if (state->stream == 2 && !*text) {
                TextState_PopStream(state);
                if (!state->stream && (state->complete || !*state->pc))
                    return 1;
            }
            break;
        case 3:
            text = TextState_RenderNextGlyph(state, state->streams[2]);
            state->streams[2] = text;
            if (state->stream == 3 && !*text) {
                TextState_PopStream(state);
                if (!state->stream && (state->complete || !*state->pc))
                    return 1;
            }
            break;
        case 4:
            text = TextState_RenderNextGlyph(state, state->streams[3]);
            state->streams[3] = text;
            if (state->stream == 4 && !*text) {
                TextState_PopStream(state);
                if (!state->stream && (state->complete || !*state->pc))
                    return 1;
            }
            break;
    }
    return 0;
}

const u8 *TextState_GetActiveStream(struct MessagePlaybackState *state)
{
    switch (state->stream) {
        case 0:
            return state->pc;
        case 1:
            return state->streams[0];
        case 2:
            return state->streams[1];
        case 3:
            return state->streams[2];
        case 4:
            return state->streams[3];
        default:
            return 0;
    }
}

void TextState_Reset(struct MessagePlaybackState *state)
{
    state->palette = 0;
    state->depth = 0;
    state->stream = 0;
    if (state->wrap != 2)
        state->wrap = 0;
}

void TextState_SetBounds(struct MessagePlaybackState *state, int left, int top, int width,
                         int height)
{
    state->left = left;
    state->top = top;
    state->width = width;
    state->height = height;
    state->x = left;
    state->y = top;
}

void TextState_ResetPlaybackMode(struct MessagePlaybackState *state)
{
    s32 mode;

    state->characterTimer = 0;
    mode = (s16)gGameState->textDelay;
    state->characterDelay = mode;
}

void TextState_SetBounds(struct MessagePlaybackState *, int, int, int, int);

void TextState_Reset(struct MessagePlaybackState *);

void TextState_ResetPlaybackMode(struct MessagePlaybackState *);

void TextState_Init(struct MessagePlaybackState *p, int x, int y, int w, int h)
{
    TextState_SetBounds(p, x, y, w, h);
    TextState_Reset(p);
    TextState_ResetPlaybackMode(p);
    p->skip = 0;
    p->busy = 0;
    p->defaultDelay = p->characterDelay;
    p->lastWidth = 0;
    p->choiceCount = 0;
    p->pc = 0;
    p->streams[0] = 0;
    p->streams[1] = 0;
    p->streams[2] = 0;
    p->streams[3] = 0;
    p->speaker = -1;
    p->pauseOnTags = 1;
    p->frame = 0;
    p->wrap = 0;
}

u32 TextState_SetNumber(void *playback, int index, int number)
{
    struct MessagePlaybackState *state = playback;

    state->numbers[index] = number;
}

u32 TextState_SetString(void *playback, u32 index, u32 string)
{
    struct MessagePlaybackState *state = playback;

    state->strings[index] = (const u8 *)string;
#ifdef UBFIX
    return 0; // the ROM falls off the end with a leftover EWRAM address in r0 (0x020034AC when staged)
#endif
}

s32 TextState_SetChoiceProcedures(struct MessagePlaybackState *state, s32 count, u32 *procedures)
{
    s32 i;

    for (i = 0; i < count; i++)
        state->choices[i] = procedures[i];
    state->choiceCount = count;
}

int TextState_GetNumberWidth(struct MessagePlaybackState *state, int index)
{
    int value = state->numbers[index];
    int width = (u32)value >> 31;
    int magnitude = value;

    if (value < 0)
        magnitude = -value;
    value = magnitude;
    if (value > 9999999)
        width += 8;
    else if (value > 999999)
        width += 7;
    else if (value > 99999)
        width += 6;
    else if (value > 9999)
        width += 5;
    else if (value > 999)
        width += 4;
    else if (value > 99)
        width += 3;
    else if (value > 9)
        width += 2;
    else
        width++;
    return width;
}

int TextState_GetNumberWidth(struct MessagePlaybackState *, int);

int TextState_MeasureStringLine(struct MessagePlaybackState *state, int index)
{
    const u8 *text = state->strings[index];
    int width = 0;
    u32 c;

    for (;;) {
        c = *text;
        c <<= 24;
        if ((s32)c >= 0) {
            c >>= 24;
            if (!c)
                break;
            if (c == '\n')
                break;
            if (*text == '<') {
                const u8 *end;

                text++;
                if (!*text)
                    return width;
                end = text;
                if (!Text_ComparePrefix(text, "VAR", 3)) {
                    int hasValue = 0;
                    int length = 0;
                    int number;

                    while (*end != '>') {
                        int ch;

                        if (!*end) {
                            end++;
                            break;
                        }
                        ch = *end;
                        if (ch == '=')
                            hasValue = 1;
                        else if (hasValue)
                            state->tag.value[length++] = ch;
                        end++;
                    }
                    state->tag.value[length] = 0;
                    if (hasValue && length)
                        number = Text_ParseDecimal(state->tag.value, length);
                    else
                        number = 0;
                    width += TextState_GetNumberWidth(state, number);
                    Text_FindChar(end, '>');
                } else {
                    Text_FindChar(text, '>');
                }
                if (!*text)
                    break;
            } else if (*text == 0x1F) {
                u16 code = Text_DecodeGlyphEscape(text);

                if (code == 0xFFFF)
                    width += 2;
                else if (code & 0xFF00)
                    width += 2;
                else
                    width++;
                text += 2;
            } else {
                width++;
                text++;
            }
        } else {
            width += 2;
            text += 2;
        }
    }
    return width;
}
