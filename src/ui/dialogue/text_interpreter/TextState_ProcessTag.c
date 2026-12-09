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
extern const u8 gTextStateTagWeight[]; /* WEIGHT */
extern const u8 gTextStateTagNonsel[]; /* NONSEL */
extern const u8 gTextStateTagUvmoji[]; /* UVMOJI */
extern const u8 gTextStateTagWait[]; /* WAIT */
extern const u8 gTextStateTagProc[]; /* PROC */
extern const u8 gTextStateTagName[]; /* NAME */
extern const u8 gTextStateTagBike[]; /* BIKE */
extern const u8 gTextStateTagLabel[]; /* LABEL */
extern const u8 gTextStateSpeakerNone[]; /* NONE */
extern const u8 gTextStateSpeakerRDjango[]; /* R_DJANGO */
extern const u8 gTextStateSpeakerBDjango[]; /* B_DJANGO */
extern const u8 gTextStateSpeakerWDjango[]; /* W_DJANGO */
extern const u8 gTextStateSpeakerOtenko[]; /* OTENKO */
extern const u8 gTextStateSpeakerSabataB[]; /* SABATA_B */
extern const u8 gTextStateSpeakerSabata[]; /* SABATA */
extern const u8 gTextStateSpeakerSmith[]; /* SMITH */
extern const u8 gTextStateSpeakerRita[]; /* RITA */
extern const u8 gTextStateSpeakerZaji[]; /* ZAJI */
extern const u8 gTextStateSpeakerSumire[]; /* SUMIRE */
extern const u8 gTextStateSpeakerKuro[]; /* KURO */
extern const u8 gTextStateSpeakerKid[]; /* KID */
extern const u8 gTextStateSpeakerShaian[]; /* SHAIAN */
extern const u8 gTextStateSpeakerLady[]; /* LADY */
extern const u8 gTextStateSpeakerCoffin[]; /* COFFIN */
extern const u8 gTextStateSpeakerClock[]; /* CLOCK */
extern const u8 gTextStateSpeakerPeople1[]; /* PEOPLE1 */
extern const u8 gTextStateSpeakerPeople2[]; /* PEOPLE2 */
extern const u8 gTextStateSpeakerPeople3[]; /* PEOPLE3 */
extern const u8 gTextStateSpeakerHakusyaku[]; /* HAKUSYAKU */
extern const u8 gTextStateSpeakerFres[]; /* FRES */
extern const u8 gTextStateSpeakerNeez[]; /* NEEZ */
extern const u8 gTextStateSpeakerRata[]; /* RATA */
extern const u8 gTextStateSpeakerKarmira[]; /* KARMIRA */
extern const u8 gTextStateSpeakerCoach[]; /* COACH */
extern const u8 gTextStateSpeakerRockman[]; /* ROCKMAN */
extern const u8 gTextStateSpeakerTrinity[]; /* TRINITY */
extern const u8 gTextStateSpeakerHatena[]; /* HATENA */
extern const u8 gTextStateNameGarigarikun[]; /* GARIGARIKUN */
extern const u8 gTextStateNameFutari[]; /* FUTARI */
extern const u8 gTextStateSpeakerPlayer[]; /* PLAYER */
extern const u8 gTextStateTagFaceoff[]; /* FACEOFF */
extern const u8 gTextStateTagLock[]; /* LOCK */
extern const u8 gTextStateTagExtend[]; /* EXTEND */
extern const u8 gTextStateTagSound[]; /* SOUND */
extern const u8 gTextStateTagVar[]; /* VAR */
extern const u8 gTextStateTagMojise[]; /* MOJISE */
extern const u8 gTextStateTextSoundSystem[]; /* MOJISE_SYSTEM */
extern const u8 gTextStateTextSoundTalk[]; /* MOJISE_TALK */
extern const u8 gTextStateTagEnd[]; /* END */
extern const u8 gTextStateTagParen[]; /* PAREN */
extern const u8 gTextStateTagAlter[]; /* ALTER */
extern const u8 gTextStateTagWeightEnd[]; /* /WEIGHT */
extern const u8 gTextStateTagNonselEnd[]; /* /NONSEL */
extern const u8 gTextStateTagUvmojiEnd[]; /* /UVMOJI */
extern const u8 gTextStateTagLabelEnd[]; /* /LABEL */
extern const u8 gTextStateTagParenEnd[]; /* /PAREN */
extern const u8 gTextStateTagAlterEnd[]; /* /ALTER */
const u8 *TextState_ProcessTag(struct MessagePlaybackState *state, const u8 *tag)
{
    const u8 *end = tag;
    int result;

    if (*tag != '/') {
        if (!Text_ComparePrefix(tag, gTextStateTagWeight, 6)) {
            state->palette = 1;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, gTextStateTagNonsel, 6)) {
            state->palette = 2;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, gTextStateTagUvmoji, 6)) {
            state->palette = 2;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, gTextStateTagWait, 4)) {
            end = TextState_ParseTagValue(state, tag);
            if (state->tag.hasValue && state->tag.length)
                state->characterDelay = Text_ParseDecimal(state->tag.value, state->tag.length);
            else {
                int delay = (s16)gGameState->unk12;

                state->characterDelay = delay;
            }
        } else if (!Text_ComparePrefix(tag, gTextStateTagProc, 4)) {
            int choice;

            end = TextState_ParseTagValue(state, tag);
            if (state->tag.hasValue && state->tag.length)
                choice = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                choice = 0;
            state->selectedChoices[state->selectedCount] = choice;
            state->selectedCount++;
        } else if (!Text_ComparePrefix(tag, gTextStateTagName, 4)) {
            state->streams[0] = PlayerName_GetBuffer();
            TextState_PushStream(state, 1);
            end = Text_FindChar(tag, '>');
            state->hold = 1;
        } else if (!Text_ComparePrefix(tag, gTextStateTagBike, 4)) {
            state->streams[3] = GameState_GetBikeName();
            TextState_PushStream(state, 4);
            end = Text_FindChar(tag, '>');
            state->hold = 1;
        } else if (!Text_ComparePrefix(tag, gTextStateTagLabel, 5)) {
            const u8 *name;
            int speaker;

            end = TextState_ParseTagValue(state, tag);
            if (!state->tag.hasValue || !state->tag.length) {
                speaker = 255;
            } else {
                name = state->tag.value;
                if (!Text_ComparePrefix(name, gTextStateSpeakerNone, 4))
                    speaker = 255;
                else if ((speaker = Text_ComparePrefix(name, gTextStateSpeakerRDjango, 8)) &&
                         (speaker = Text_ComparePrefix(name, gTextStateSpeakerBDjango, 8)) &&
                         (speaker = Text_ComparePrefix(name, gTextStateSpeakerWDjango, 8))) {
                    if (!Text_ComparePrefix(name, gTextStateSpeakerOtenko, 6))
                        speaker = 3;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerSabataB, 8))
                        speaker = 5;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerSabata, 6))
                        speaker = 4;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerSmith, 5))
                        speaker = 6;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerRita, 4))
                        speaker = 7;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerZaji, 4))
                        speaker = 8;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerSumire, 6))
                        speaker = 9;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerKuro, 4))
                        speaker = 10;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerKid, 3))
                        speaker = 11;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerShaian, 6))
                        speaker = 12;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerLady, 4))
                        speaker = 13;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerCoffin, 6))
                        speaker = 14;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerClock, 5))
                        speaker = 15;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerPeople1, 7))
                        speaker = 16;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerPeople2, 7))
                        speaker = 17;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerPeople3, 7))
                        speaker = 18;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerHakusyaku, 9))
                        speaker = 19;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerFres, 4))
                        speaker = 20;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerNeez, 4))
                        speaker = 21;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerRata, 4))
                        speaker = 22;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerKarmira, 7))
                        speaker = 23;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerCoach, 9))
                        speaker = 24;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerRockman, 7))
                        speaker = 25;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerTrinity, 7))
                        speaker = 26;
                    else if (!Text_ComparePrefix(name, gTextStateSpeakerHatena, 6))
                        speaker = 27;
                    else {
                        result = (int)name;
                        if (!Text_ComparePrefix((const u8 *)result, gTextStateNameGarigarikun, 11))
                            speaker = 30;
                        else if (!Text_ComparePrefix((const u8 *)result, gTextStateNameFutari, 6))
                            speaker = TextState_GetPairSpeakerLabel();
                        else {
                            result = 0;
                            if (!Text_ComparePrefix(name, gTextStateSpeakerPlayer, 6))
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
        } else if (!Text_ComparePrefix(tag, gTextStateTagFaceoff, 7)) {
            state->speaker = -1;
            end = Text_FindChar(tag, '>');
        } else if (!Text_ComparePrefix(tag, gTextStateTagLock, 4)) {
            int value;

            end = TextState_ParseTagValue(state, end);
            if (state->tag.hasValue && state->tag.length)
                value = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                value = 0;
            state->frame = value;
        } else if (!Text_ComparePrefix(tag, gTextStateTagExtend, 6)) {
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
        } else if (!Text_ComparePrefix(tag, gTextStateTagSound, 5)) {
            int value;

            end = TextState_ParseTagValue(state, end);
            if (state->tag.hasValue && state->tag.length)
                value = Text_ParseDecimal(state->tag.value, state->tag.length);
            else
                value = 221;
            Sound_PlaySong(value);
        } else if (!Text_ComparePrefix(tag, gTextStateTagVar, 3)) {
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
        } else if (!(result = Text_ComparePrefix(tag, gTextStateTagMojise, 6))) {
            const u8 *name;

            end = TextState_ParseTagValue(state, end);
            name = state->tag.value;
            if (!Text_ComparePrefix(name, gTextStateTextSoundSystem, 13))
                state->spacing = 0;
            else if (!Text_ComparePrefix(name, gTextStateTextSoundTalk, 11))
                state->spacing = 1;
            else
                state->spacing = 0;
        } else if (!Text_ComparePrefix(tag, gTextStateTagEnd, 3)) {
            state->streams[0] = PlayerName_GetBuffer();
            end = Text_FindChar(end, '>');
            state->complete = 1;
        } else if (!Text_ComparePrefix(tag, gTextStateTagParen, 5)) {
            if (state->unknown10) {
                TextState_PlayGlyphSound(state, '[');
                TextState_DrawNarrowGlyph(state, ';');
            }
            end = Text_FindChar(end, '>');
        } else if (!Text_ComparePrefix(tag, gTextStateTagAlter, 5)) {
            state->palette = 1;
            end = Text_FindChar(end, '>');
        }
    } else if (!Text_ComparePrefix(tag, gTextStateTagWeightEnd, 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, gTextStateTagNonselEnd, 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, gTextStateTagUvmojiEnd, 7)) {
        state->palette = 0;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, gTextStateTagLabelEnd, 6)) {
        state->busy = 0;
        state->characterDelay = state->defaultDelay;
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, gTextStateTagParenEnd, 5)) {
        if (state->unknown10) {
            TextState_PlayGlyphSound(state, ']');
            TextState_DrawNarrowGlyph(state, '=');
        }
        end = Text_FindChar(tag, '>');
    } else if (!Text_ComparePrefix(tag, gTextStateTagAlterEnd, 6)) {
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
