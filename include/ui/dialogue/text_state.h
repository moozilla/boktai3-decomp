#ifndef GUARD_INCLUDE_UI_DIALOGUE_TEXT_STATE_H
#define GUARD_INCLUDE_UI_DIALOGUE_TEXT_STATE_H

#include "global.h"

/* Parsed markup argument and scratch space for formatting substitutions. */
struct MessageTagScratch {
    s32 hasValue, length;
    u8 value[64];
    u8 unknown78[4];
    u8 number[12];
};

/* Shared text interpreter storage embedded in the message-window task. */
struct MessagePlaybackState {
    u8 x, y, left, top, width, height, palette;
    u8 stream; /* which stream feeds the text: 0 script, 1-4 inserted strings */
    u8 characterTimer, characterDelay, skip, busy, defaultDelay, choiceCount;
    u8 hold, complete, unknown10, voice, toggle, lastWidth, pauseOnTags;
    s8 speaker;
    u8 instant, wrap;
    u32 frame;
    const u8 *pc, *streams[4];
    struct MessageTagScratch tag;
    u32 numbers[16], choices[16];
    u8 depth, styles[7];
    const u8 *strings[16];
    u32 selectedCount;
    u8 selectedChoices[16];
};

typedef char MessagePlaybackStateSizeCheck[sizeof(struct MessagePlaybackState) == 0x164 ? 1 : -1];

#endif
