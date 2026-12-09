#include "ui/dialogue/message_window.h"

int Text_ComparePrefix(const u8 *, const u8 *, int);
const u8 *TextState_ParseTagValue(struct MessagePlaybackState *, const u8 *);
int Text_ParseDecimal(const u8 *, int);
void TextState_PushStream(struct MessagePlaybackState *, int);
void TextState_PlayGlyphSound(struct MessagePlaybackState *, int);
int TextState_DrawNarrowGlyph(struct MessagePlaybackState *, int);
void Text_FormatDecimal(u8 *, int);
const u8 *Text_FindChar(const u8 *, u8);
const u8 *PlayerName_GetBuffer(void);
const u8 *GameState_GetBikeName(void);
int TextState_GetPairSpeakerLabel(void);
int TextState_GetPlayerSpeakerLabel(void);
extern const u8 TextState_TagWeight[]; /* WEIGHT */
extern const u8 TextState_TagNonsel[]; /* NONSEL */
extern const u8 TextState_TagUvmoji[]; /* UVMOJI */
extern const u8 TextState_TagWait[]; /* WAIT */
extern const u8 TextState_TagProc[]; /* PROC */
extern const u8 TextState_TagName[]; /* NAME */
extern const u8 TextState_TagBike[]; /* BIKE */
extern const u8 TextState_TagLabel[]; /* LABEL */
extern const u8 TextState_SpeakerNone[]; /* NONE */
extern const u8 TextState_SpeakerRDjango[]; /* R_DJANGO */
extern const u8 TextState_SpeakerBDjango[]; /* B_DJANGO */
extern const u8 TextState_SpeakerWDjango[]; /* W_DJANGO */
extern const u8 TextState_SpeakerOtenko[]; /* OTENKO */
extern const u8 TextState_SpeakerSabataB[]; /* SABATA_B */
extern const u8 TextState_SpeakerSabata[]; /* SABATA */
extern const u8 TextState_SpeakerSmith[]; /* SMITH */
extern const u8 TextState_SpeakerRita[]; /* RITA */
extern const u8 TextState_SpeakerZaji[]; /* ZAJI */
extern const u8 TextState_SpeakerSumire[]; /* SUMIRE */
extern const u8 TextState_SpeakerKuro[]; /* KURO */
extern const u8 TextState_SpeakerKid[]; /* KID */
extern const u8 TextState_SpeakerShaian[]; /* SHAIAN */
extern const u8 TextState_SpeakerLady[]; /* LADY */
extern const u8 TextState_SpeakerCoffin[]; /* COFFIN */
extern const u8 TextState_SpeakerClock[]; /* CLOCK */
extern const u8 TextState_SpeakerPeople1[]; /* PEOPLE1 */
extern const u8 TextState_SpeakerPeople2[]; /* PEOPLE2 */
extern const u8 TextState_SpeakerPeople3[]; /* PEOPLE3 */
extern const u8 TextState_SpeakerHakusyaku[]; /* HAKUSYAKU */
extern const u8 TextState_SpeakerFres[]; /* FRES */
extern const u8 TextState_SpeakerNeez[]; /* NEEZ */
extern const u8 TextState_SpeakerRata[]; /* RATA */
extern const u8 TextState_SpeakerKarmira[]; /* KARMIRA */
extern const u8 TextState_SpeakerCoach[]; /* COACH */
extern const u8 TextState_SpeakerRockman[]; /* ROCKMAN */
extern const u8 TextState_SpeakerTrinity[]; /* TRINITY */
extern const u8 TextState_SpeakerHatena[]; /* HATENA */
extern const u8 TextState_NameGarigarikun[]; /* GARIGARIKUN */
extern const u8 TextState_NameFutari[]; /* FUTARI */
extern const u8 TextState_SpeakerPlayer[]; /* PLAYER */
extern const u8 TextState_TagFaceoff[]; /* FACEOFF */
extern const u8 TextState_TagLock[]; /* LOCK */
extern const u8 TextState_TagExtend[]; /* EXTEND */
extern const u8 TextState_TagSound[]; /* SOUND */
extern const u8 TextState_TagVar[]; /* VAR */
extern const u8 TextState_TagMojise[]; /* MOJISE */
extern const u8 TextState_TextSoundSystem[]; /* MOJISE_SYSTEM */
extern const u8 TextState_TextSoundTalk[]; /* MOJISE_TALK */
extern const u8 TextState_TagEnd[]; /* END */
extern const u8 TextState_TagParen[]; /* PAREN */
extern const u8 TextState_TagAlter[]; /* ALTER */
extern const u8 TextState_TagWeightEnd[]; /* /WEIGHT */
extern const u8 TextState_TagNonselEnd[]; /* /NONSEL */
extern const u8 TextState_TagUvmojiEnd[]; /* /UVMOJI */
extern const u8 TextState_TagLabelEnd[]; /* /LABEL */
extern const u8 TextState_TagParenEnd[]; /* /PAREN */
extern const u8 TextState_TagAlterEnd[]; /* /ALTER */
const u8 *TextState_ProcessTag(struct MessagePlaybackState *state, const u8 *tag)
{
    const u8 *end = tag;
    int result;

    if (*tag != '/') {
        if (!Text_ComparePrefix(tag, TextState_TagWeight, 6)) {
            state->palette = 1;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, TextState_TagNonsel, 6)) {
            state->palette = 2;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, TextState_TagUvmoji, 6)) {
            state->palette = 2;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, TextState_TagWait, 4)) {
            end = TextState_ParseTagValue(state, tag);
            if (state->tag.hasValue && state->tag.length)
                state->characterDelay = Text_ParseDecimal(state->tag.value, state->tag.length);
            else {
                int delay = (s16)gGameState->unk12;

                state->characterDelay = delay;
            }
        } else if (!Text_ComparePrefix(tag, TextState_TagProc, 4)) {
            int choice;

            end = TextState_ParseTagValue(state, tag);
            if (state->tag.hasValue && state->tag.length)
                choice = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                choice = 0;
            state->selectedChoices[state->selectedCount] = choice;
            state->selectedCount++;
        } else if (!Text_ComparePrefix(tag, TextState_TagName, 4)) {
            state->streams[0] = PlayerName_GetBuffer();
            TextState_PushStream(state, 1);
            end = Text_FindChar(tag, '>');
            state->hold = 1;
        } else if (!Text_ComparePrefix(tag, TextState_TagBike, 4)) {
            state->streams[3] = GameState_GetBikeName();
            TextState_PushStream(state, 4);
            end = Text_FindChar(tag, '>');
            state->hold = 1;
        } else if (!Text_ComparePrefix(tag, TextState_TagLabel, 5)) {
            const u8 *name;
            int speaker;

            end = TextState_ParseTagValue(state, tag);
            if (!state->tag.hasValue || !state->tag.length) {
                speaker = 255;
            } else {
                name = state->tag.value;
                if (!Text_ComparePrefix(name, TextState_SpeakerNone, 4))
                    speaker = 255;
                else if ((speaker = Text_ComparePrefix(name, TextState_SpeakerRDjango, 8)) &&
                         (speaker = Text_ComparePrefix(name, TextState_SpeakerBDjango, 8)) &&
                         (speaker = Text_ComparePrefix(name, TextState_SpeakerWDjango, 8))) {
                    if (!Text_ComparePrefix(name, TextState_SpeakerOtenko, 6))
                        speaker = 3;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerSabataB, 8))
                        speaker = 5;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerSabata, 6))
                        speaker = 4;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerSmith, 5))
                        speaker = 6;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerRita, 4))
                        speaker = 7;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerZaji, 4))
                        speaker = 8;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerSumire, 6))
                        speaker = 9;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerKuro, 4))
                        speaker = 10;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerKid, 3))
                        speaker = 11;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerShaian, 6))
                        speaker = 12;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerLady, 4))
                        speaker = 13;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerCoffin, 6))
                        speaker = 14;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerClock, 5))
                        speaker = 15;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerPeople1, 7))
                        speaker = 16;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerPeople2, 7))
                        speaker = 17;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerPeople3, 7))
                        speaker = 18;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerHakusyaku, 9))
                        speaker = 19;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerFres, 4))
                        speaker = 20;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerNeez, 4))
                        speaker = 21;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerRata, 4))
                        speaker = 22;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerKarmira, 7))
                        speaker = 23;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerCoach, 9))
                        speaker = 24;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerRockman, 7))
                        speaker = 25;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerTrinity, 7))
                        speaker = 26;
                    else if (!Text_ComparePrefix(name, TextState_SpeakerHatena, 6))
                        speaker = 27;
                    else {
                        result = (int)name;
                        if (!Text_ComparePrefix((const u8 *)result, TextState_NameGarigarikun, 11))
                            speaker = 30;
                        else if (!Text_ComparePrefix((const u8 *)result, TextState_NameFutari, 6))
                            speaker = TextState_GetPairSpeakerLabel();
                        else {
                            result = 0;
                            if (!Text_ComparePrefix(name, TextState_SpeakerPlayer, 6))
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
        } else if (!Text_ComparePrefix(tag, TextState_TagFaceoff, 7)) {
            state->speaker = -1;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, TextState_TagLock, 4)) {
            int value;

            end = TextState_ParseTagValue(state, end);
            if (state->tag.hasValue && state->tag.length)
                value = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                value = 0;
            state->frame = value;
        } else if (!Text_ComparePrefix(tag, TextState_TagExtend, 6)) {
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
        } else if (!Text_ComparePrefix(tag, TextState_TagSound, 5)) {
            int value;

            end = TextState_ParseTagValue(state, end);
            if (state->tag.hasValue && state->tag.length)
                value = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                value = 221;
            Sound_PlaySong(value);
        } else if (!Text_ComparePrefix(tag, TextState_TagVar, 3)) {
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
        } else if (!(result = Text_ComparePrefix(tag, TextState_TagMojise, 6))) {
            const u8 *name;

            end = TextState_ParseTagValue(state, end);
            name = state->tag.value;
            if (!Text_ComparePrefix(name, TextState_TextSoundSystem, 13))
                state->spacing = 0;
            else if (!Text_ComparePrefix(name, TextState_TextSoundTalk, 11))
                state->spacing = 1;
            else
                state->spacing = 0;
        } else if (!Text_ComparePrefix(tag, TextState_TagEnd, 3)) {
            state->streams[0] = PlayerName_GetBuffer();
            end = Text_FindChar(end, '>');
            state->complete = 1;
        } else if (!Text_ComparePrefix(tag, TextState_TagParen, 5)) {
            if (state->unknown10) {
                TextState_PlayGlyphSound(state, '[');
                TextState_DrawNarrowGlyph(state, ';');
            }
            end = Text_FindChar(end, '>');
        } else if (!Text_ComparePrefix(tag, TextState_TagAlter, 5)) {
            state->palette = 1;
            end = Text_FindChar(end, '>');
        }
    } else if (!Text_ComparePrefix(tag, TextState_TagWeightEnd, 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, TextState_TagNonselEnd, 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, TextState_TagUvmojiEnd, 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, TextState_TagLabelEnd, 6)) {
        state->busy = 0;
        state->characterDelay = state->defaultDelay;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, TextState_TagParenEnd, 5)) {
        if (state->unknown10) {
            TextState_PlayGlyphSound(state, ']');
            TextState_DrawNarrowGlyph(state, '=');
        }
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, TextState_TagAlterEnd, 6)) {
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
