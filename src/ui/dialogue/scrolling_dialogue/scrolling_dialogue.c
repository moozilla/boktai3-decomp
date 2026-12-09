#include "ui/dialogue/scrolling_dialogue.h"
#include "engine/input.h"
#include "gba/io_reg.h"
static const u8 sScrollingDialogueEmptyScript[] = {0x20, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};

void ScrollingDialogue_ClearTextArea(struct ScrollingDialogue *dialogue)
{
    struct MessagePlaybackState *text = &dialogue->text;
    TextWindow_BlankRect(0, 18, 32, 2);
    BackgroundMap_ClearTextRect(0, 18, 32, 2);
    TextState_SetBounds(text, 0, 18, 32, 2);
}

int ScrollingDialogue_ResetPlayback(struct ScrollingDialogue *dialogue, int clear)
{
    struct MessagePlaybackState *text = &dialogue->text;

    if (clear)
        ScrollingDialogue_ClearTextArea(dialogue);
    dialogue->row = 0;
    dialogue->column = 0;
    dialogue->ticks = 0;
    dialogue->scrolling = 0;
    dialogue->delay = 30;
    dialogue->blocked = 0;
    dialogue->wait = 0;
    text->pc = dialogue->script;
    text->stream = 0;
    text->wrap = 2;
    TextState_Reset(text);
}

void ScrollingDialogue_UpdatePlayback(struct ScrollingDialogue *dialogue)
{
    struct MessagePlaybackState *text = &dialogue->text;
    int advance = 0;
    const u8 *cursor;

    if (dialogue->scrolling) {
        if (!dialogue->delay) {
            if (gPadState[0] & SELECT_BUTTON)
                dialogue->ticks = (dialogue->ticks & ~(SCROLL_FAST_TICKS - 1)) + SCROLL_FAST_TICKS;
            else
                dialogue->ticks++;
            advance = 1;
        } else {
            dialogue->delay--;
        }
    } else {
        dialogue->ticks = (dialogue->ticks & ~(SCROLL_COLUMN_TICKS - 1)) + SCROLL_COLUMN_TICKS;
        advance = 1;
    }
    if (!(dialogue->ticks & (SCROLL_COLUMN_TICKS - 1))) {
        if (dialogue->scrolling && !dialogue->delay && dialogue->blocked)
            dialogue->blocked = 0;
        if (!dialogue->wait && !dialogue->scrolling && dialogue->column == SCROLL_COLUMNS - 1 &&
            (dialogue->ticks & (SCROLL_COLUMN_TICKS * 2 - 1)) == SCROLL_COLUMN_TICKS) {
            const u8 *next = TextState_GetActiveStream(text);

            if (next && (s8)*next < 0) {
                dialogue->ticks -= SCROLL_COLUMN_TICKS;
                dialogue->scrolling = 1;
                dialogue->blocked = 1;
            }
        }
        if (!dialogue->blocked && advance) {
            TextWindow_BlankRect(dialogue->row, SCROLL_TEXT_Y, 1, 2);
            BackgroundMap_ClearTextRect(dialogue->row, SCROLL_TEXT_Y, 1, 2);
            dialogue->row++;
            cursor = TextState_GetActiveStream(text);
            if (cursor) {
                while (1) {
                    if (*cursor == '<') {
                        TextState_StepPlayback(text);
                        if (text->hold) {
                            cursor = TextState_GetActiveStream(text);
                            if (!text->stream && !*cursor)
                                dialogue->wait = SCROLL_TRAILING_BLANKS;
                            continue;
                        }
                    }
                    break;
                }
                if ((s8)*cursor >= 0) {
                    TextState_SetBounds(&dialogue->text, dialogue->column, SCROLL_TEXT_Y, 1, 2);
                    dialogue->column++;
                    if (dialogue->wait > 0) {
                        TextState_DrawNarrowGlyph(text, 0);
                        dialogue->wait--;
                        if (dialogue->wait <= 0) {
                            text->pc = dialogue->script;
                            dialogue->wait = 0;
                        }
                    } else if (TextState_StepPlayback(text)) {
                        dialogue->wait = SCROLL_TRAILING_BLANKS;
                    }
                } else if ((!(dialogue->column & 1) &&
                            !(dialogue->ticks & (SCROLL_COLUMN_TICKS * 2 - 1))) ||
                           ((dialogue->column & 1) &&
                            (dialogue->ticks & (SCROLL_COLUMN_TICKS * 2 - 1)) ==
                                SCROLL_COLUMN_TICKS)) {
                    if (dialogue->wait > 0) {
                        TextState_DrawNarrowGlyph(text, 0);
                        dialogue->column++;
                        dialogue->wait--;
                        if (dialogue->wait <= 0) {
                            text->pc = dialogue->script;
                            dialogue->wait = 0;
                        }
                    } else {
                        TextState_SetBounds(&dialogue->text, dialogue->column, SCROLL_TEXT_Y, 2, 2);
                        dialogue->column += 2;
                        if (TextState_StepPlayback(text))
                            dialogue->wait = SCROLL_TRAILING_BLANKS;
                    }
                }
            }
            if (dialogue->column > SCROLL_COLUMNS - 1) {
                if (!dialogue->scrolling)
                    dialogue->scrolling = 1;
                dialogue->column -= SCROLL_COLUMNS;
            }
            if (dialogue->row > SCROLL_COLUMNS - 1)
                dialogue->row -= SCROLL_COLUMNS;
        }
    }
    if (!dialogue->scrolling)
        ScrollingDialogue_UpdatePlayback(dialogue);
}

int ScrollingDialogue_Show(struct ScrollingDialogue *dialogue)
{
    if (dialogue->active)
        return -1;
    dialogue->ticks = 0;
    ScrollingDialogue_ResetPlayback(dialogue, 1);
    gVBlankDialogueState = 1;
    dialogue->active = 1;
    return 0;
}

int ScrollingDialogue_Hide(struct ScrollingDialogue *dialogue)
{
    if (!dialogue->active)
        return -1;
    ScrollingDialogue_ClearScript();
    gVBlankDialogueState = 0;
    dialogue->active = 0;
    return 0;
}

int ScrollingDialogue_OnTaskUpdate(struct ScrollingDialogue *dialogue)
{
    struct MessagePlaybackState *text;
    if (dialogue->showRequest) {
        ScrollingDialogue_Show(dialogue);
        dialogue->showRequest = 0;
    }
    if (dialogue->hideRequest) {
        ScrollingDialogue_Hide(dialogue);
        dialogue->hideRequest = 0;
    }
    if (dialogue->active) {
        text = &dialogue->text;
        TextState_ClearSelectedChoices(text);
        ScrollingDialogue_UpdatePlayback(dialogue);
        if (dialogue->scrolling)
            gDialogueScrollOffset = dialogue->ticks;
        else
            gDialogueScrollOffset = 0;
        dialogue->frames++;
        TextState_RunSelectedProcedures(text);
    }
    return 0;
}

int ScrollingDialogue_OnTaskDestroy(struct ScrollingDialogue *dialogue)
{
    if (dialogue->active)
        dialogue->active = 0;
    gDialogueScrollOffset = 0;
    gScrollingDialogue = 0;
    return 0;
}

int ScrollingDialogue_Init(struct ScrollingDialogue *dialogue)
{
    struct MessagePlaybackState *text;
    gScrollingDialogue = dialogue;
    text = &dialogue->text;
    dialogue->active = 0;
    dialogue->showRequest = 0;
    dialogue->hideRequest = 0;
    dialogue->frames = 0;
    dialogue->row = 0;
    dialogue->column = 0;
    TextState_Init(text, 0, 18, 2, 2);
    text->pauseOnTags = 0;
    dialogue->script = sScrollingDialogueEmptyScript;
    text->pc = sScrollingDialogueEmptyScript;
    ScrollingDialogue_ResetPlayback(dialogue, 0);
    text->spacing = 0;
    text->skip = 1;
    dialogue->ticks = 0;
    gDialogueScrollOffset = 0;
    return 0;
}

struct ScrollingDialogue *ScrollingDialogue_Create(void)
{
    struct ScrollingDialogue *dialogue;
    if (gScrollingDialogue != 0)
        return gScrollingDialogue;
    dialogue = Task_Create(0x3, sizeof(struct ScrollingDialogue));
    if (dialogue != 0) {
        Task_SetCallbacks(dialogue, (void (*)(void *))ScrollingDialogue_OnTaskUpdate,
                          (void (*)(void *))ScrollingDialogue_OnTaskDestroy);
        if (ScrollingDialogue_Init(dialogue) < 0) {
            Task_Kill(dialogue);
            return 0;
        }
    }
    return dialogue;
}

int ScrollingDialogue_SetScript(const u8 *script)
{
    struct ScrollingDialogue *dialogue = gScrollingDialogue;

    if (!dialogue)
        return -1;
    dialogue->script = script;
    ScrollingDialogue_ResetPlayback(dialogue, 1);
    return 0;
}

u32 ScrollingDialogue_ClearScript(void)
{
    return ScrollingDialogue_SetScript(sScrollingDialogueEmptyScript);
}

int ScrollingDialogue_SetNumberArgument(int index, int value)
{
    struct ScrollingDialogue *dialogue = gScrollingDialogue;

    if (!dialogue)
        return -1;
    TextState_SetNumber(&dialogue->text, index, value);
    return 0;
}

s32 ScrollingDialogue_SetNumberArgumentFromScript(void)
{
    s32 index = Script_GetValue();
    return ScrollingDialogue_SetNumberArgument(index, Script_GetValue());
}

s32 ScrollingDialogue_SetStringArgument(u32 a, u32 b)
{
    struct ScrollingDialogue *dialogue = gScrollingDialogue;

    if (dialogue)
        return TextState_SetString(&dialogue->text, a, b);
    return -1;
}

s32 ScrollingDialogue_SetStringFromScript(void)
{
    s32 i = Script_GetValue();
    return ScrollingDialogue_SetStringArgument(i, (u32)Script_GetTextSourcePc());
}

s32 ScrollingDialogue_SetStringReferenceFromScript(void)
{
    s32 i = Script_GetValue();
    return ScrollingDialogue_SetStringArgument(i, Script_GetStringReference());
}

s32 ScrollingDialogue_SetChoicesFromScript(void)
{
    struct ScrollingDialogue *dialogue = gScrollingDialogue;
    if (dialogue != 0) {
        struct MessagePlaybackState *text = &dialogue->text;
        text->choiceCount = 0;
        if (Script_SeekToKeyword('p')) {
            while (Script_GetPc()) {
                text->choices[text->choiceCount] = Script_GetValue();
                text->choiceCount++;
            }
            return 0;
        }
    }
    return -1;
}

s32 ScrollingDialogue_RequestShow(void)
{
    struct ScrollingDialogue *dialogue = gScrollingDialogue;

    if (!dialogue)
        return -1;
    dialogue->showRequest = 1;
    return 0;
}

int ScrollingDialogue_RequestHide(void)
{
    struct ScrollingDialogue *dialogue = gScrollingDialogue;

    if (!dialogue)
        return -1;
    dialogue->hideRequest = 1;
    return 0;
}

s32 ScrollingDialogue_HideImmediately(void)
{
    if (!gScrollingDialogue)
        return -1;
    ScrollingDialogue_Hide(gScrollingDialogue);
    return 0;
}
