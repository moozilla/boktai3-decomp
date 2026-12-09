#include "ui/dialogue/choice_menu.h"
#include "ui/menu_sounds.h"
#include "engine/input.h"
#include "gba/io_reg.h"
#include "ui/widgets/scene_input.h"
#include "script/script_utility.h"

void ChoiceMenu_DispatchSelection(struct ChoiceMenu *p, s32 selection)
{
    s32 values[5];
    struct ScriptUtilityArguments args;
    if (p->useScript) {
        s32 i;
        values[0] = selection;
        for (i = 0; i < 4; i++)
            values[i + 1] = p->arguments[i];
        args.count = 5;
        args.values = values;
        if (p->script)
            Script_Call(p->script, &args);
    } else
        Callback_InvokeActor(selection, p->callback);
}

void ChoiceMenu_Select(struct ChoiceMenu *p, s32 selection)
{
    struct Choice *choice;
    if (selection >= 0) {
        if (selection >= p->count)
            selection = p->count - 1;
        choice = &p->choices[selection];
        p->leftCursor.flags &= ~CHOICE_CURSOR_UNSELECTED;
        p->rightCursor.flags &= ~CHOICE_CURSOR_UNSELECTED;
        p->leftCursor.position.x = choice->x - 7;
        p->leftCursor.position.y = choice->y;
        p->rightCursor.position.x = choice->x + 1 + (choice->width << 3);
        p->rightCursor.position.y = choice->y;
    } else {
        choice = &p->choices[p->initial];
        p->leftCursor.flags |= CHOICE_CURSOR_UNSELECTED;
        p->rightCursor.flags |= CHOICE_CURSOR_UNSELECTED;
        p->leftCursor.position.x = choice->x - 7;
        p->leftCursor.position.y = choice->y;
        p->rightCursor.position.x = choice->x + 1 + (choice->width << 3);
        p->rightCursor.position.y = choice->y;
    }
    if (selection != p->selected)
        Sound_PlaySong(SE_MENU_CURSOR);
    p->selected = selection;
}

s32 ChoiceMenu_FindSelectableRow(struct ChoiceMenu *p, s32 start, s32 direction)
{
    s32 row = start;
    s32 i;
    for (i = 0; i < p->rows; i++) {
        row += direction;
        if (row > p->rows)
            row = p->rows;
        else if (row < 0)
            row = 0;
        if (p->rowCount[row] != 0)
            return row;
    }
    return start;
}

void MessageWindow_Clear(void);

s32 ChoiceMenu_HandleInput(struct ChoiceMenu *p)
{
    p->leftCursor.flags &= ~1;
    p->rightCursor.flags &= ~1;
    if (p->selected < 0) {
        if (gPadState[1] & DPAD_ANY || (!p->wakeDelay && gPadState[1] & (A_BUTTON | B_BUTTON))) {
            ChoiceMenu_Select(p, p->initial);
            Sound_PlaySong(SE_MENU_OPEN);
        } else if (p->wakeDelay)
            p->wakeDelay--;
        return 0;
    }
    if (p->wakeDelay) {
        p->wakeDelay--;
        return 0;
    }
    if (p->held & gPadState[0]) {
        if (p->repeatDelay)
            p->repeatDelay--;
    } else
        p->repeatDelay = 0;
    p->held = gPadState[0] & DPAD_ANY;
    if (gPadState[1] & B_BUTTON) {
        if (p->allowCancel) {
            Sound_PlaySong(SE_MENU_CANCEL);
            MessageWindow_Clear();
            ChoiceMenu_DispatchSelection(p, -1);
            p->leftCursor.flags |= 1;
            p->rightCursor.flags |= 1;
            Task_Kill(p);
            return 1;
        }
    } else if (gPadState[1] & A_BUTTON) {
        Sound_PlaySong(SE_MENU_CONFIRM);
        MessageWindow_Clear();
        ChoiceMenu_DispatchSelection(p, p->selected);
        p->leftCursor.flags |= 1;
        p->rightCursor.flags |= 1;
        Task_Kill(p);
        return 1;
    }
    if (p->repeatDelay == 0) {
        s32 current = p->selected;
        struct Choice *choice = &p->choices[current];
        s32 selection, limit, column, row;
        if (gPadState[0] & DPAD_LEFT) {
            selection = current - 1;
            limit = p->rowStart[choice->row];
            if (selection < limit)
                selection = limit;
        } else if (gPadState[0] & DPAD_RIGHT) {
            selection = current + 1;
            limit = p->rowEnd[choice->row];
            if (selection > limit)
                selection = limit;
        } else if (gPadState[0] & DPAD_UP) {
            column = current - p->rowStart[choice->row];
            row = ChoiceMenu_FindSelectableRow(p, choice->row, -1);
            if (choice->row == row)
                selection = p->selected;
            else
                selection = p->rowStart[row] + column;
            if (selection < p->rowStart[row])
                selection = p->rowStart[row];
            else if (selection > p->rowEnd[row])
                selection = p->rowEnd[row];
        } else if (!(gPadState[0] & DPAD_DOWN)) {
            return 0;
        } else {
            column = current - p->rowStart[choice->row];
            row = ChoiceMenu_FindSelectableRow(p, choice->row, 1);
            if (choice->row == row)
                selection = p->selected;
            else
                selection = p->rowStart[row] + column;
            if (selection < p->rowStart[row])
                selection = p->rowStart[row];
            else if (selection > p->rowEnd[row])
                selection = p->rowEnd[row];
        }
        ChoiceMenu_Select(p, selection);
        p->repeatDelay = 30;
    }
    return 0;
}

s32 MessageWindow_GetTextCompletionState(void *);

u32 ChoiceMenu_GetHighlightColor(u32);

u32 ChoiceMenu_Update(struct ChoiceMenu *p)
{
    if (p->window != 0 && MessageWindow_GetTextCompletionState(p->window) != 0) {
        if (p->delay == 0) {
            if (ChoiceMenu_HandleInput(p) == 1)
                return 0;
        } else {
            p->delay--;
        }
        p->palette[12] = ChoiceMenu_GetHighlightColor(p->colorIndex);
        p->colorIndex = (p->colorIndex + 1) & 0x3f;
    }
    return 0;
}

u32 ChoiceMenu_Destroy(struct ChoiceMenu *p)
{
    Anim_Remove(&p->leftCursor);
    Anim_Remove(&p->rightCursor);
    return gChoiceMenu = 0;
}

void MessageWindow_SetBounds(u32, u32, u32, u32);

void MessageWindow_SetDisplayMode(u32);

int MessageWindow_SetMessageTable(void *script);

void MessageWindow_ShowMessage(u32);

void ChoiceMenu_PrintText(struct ChoiceMenu *s)
{
    MessageWindow_SetBounds(s->left, s->top, s->maxWidth, s->maxRows);
    MessageWindow_SetDisplayMode(1);
    MessageWindow_SetMessageTable(s->window);
    MessageWindow_ShowMessage(s->stringBase);
}

extern const u8 ChoiceMenu_TagAlter[], ChoiceMenu_TagExtend[], ChoiceMenu_TagVar[], ChoiceMenu_TagAlterEnd[];

s32 Text_ComparePrefix(const u8 *, const u8 *, s32);

s32 Text_ParseDecimal(const u8 *, s32);

s32 MessageWindow_GetStringWidth(s32);

s32 MessageWindow_GetNumberWidth(s32);

u8 *Text_FindChar(u8 *, s32);

u8 *ChoiceMenu_ParseTag(struct ChoiceMenu *p, u8 *text)
{
    u8 *cursor = text;
    s32 width;
    if (*text != '/') {
        if (!Text_ComparePrefix(text, ChoiceMenu_TagAlter, 5)) {
            {
                s32 found = 0, length = 0;
                while (*cursor != '>') {
                    if (!*cursor) {
                        cursor++;
                        break;
                    }
                    if (*cursor == '=')
                        found = 1;
                    else if (found)
                        p->scratch[length++] = *cursor;
                    cursor++;
                }
                p->scratch[length] = 0;
                if (found && length)
                    p->explicitWidth = Text_ParseDecimal(p->scratch, length);
                else
                    p->explicitWidth = 0;
            }
            cursor = Text_FindChar(cursor, '>');
            p->choices[p->count].x = (p->left + p->textX) << 3;
            p->choices[p->count].y = (p->top << 3) + (p->rows << 4);
            p->choices[p->count].row = p->rows;
            p->width = 0;
        } else if (!Text_ComparePrefix(text, ChoiceMenu_TagExtend, 6)) {
            s32 value;
            {
                s32 found = 0, length = 0;
                while (*cursor != '>') {
                    if (!*cursor) {
                        cursor++;
                        break;
                    }
                    if (*cursor == '=')
                        found = 1;
                    else if (found)
                        p->scratch[length++] = *cursor;
                    cursor++;
                }
                p->scratch[length] = 0;
                if (found && length)
                    value = Text_ParseDecimal(p->scratch, length);
                else
                    value = 0;
            }
            width = MessageWindow_GetStringWidth(value);
            p->width += width;
            p->textX += width;
            cursor = Text_FindChar(cursor, '>');
        } else if (!Text_ComparePrefix(text, ChoiceMenu_TagVar, 3)) {
            s32 value;
            {
                s32 found = 0, length = 0;
                while (*cursor != '>') {
                    if (!*cursor) {
                        cursor++;
                        break;
                    }
                    if (*cursor == '=')
                        found = 1;
                    else if (found)
                        p->scratch[length++] = *cursor;
                    cursor++;
                }
                p->scratch[length] = 0;
                if (found && length)
                    value = Text_ParseDecimal(p->scratch, length);
                else
                    value = 0;
            }
            width = MessageWindow_GetNumberWidth(value);
            p->width += width;
            p->textX += width;
            cursor = Text_FindChar(cursor, '>');
        } else {
            text = Text_FindChar(text, '>');
            return text;
        }
    } else if (!Text_ComparePrefix(text, ChoiceMenu_TagAlterEnd, 6)) {
        cursor = Text_FindChar(text, '>');
        if (p->explicitWidth)
            p->choices[p->count].width = p->explicitWidth;
        else
            p->choices[p->count].width = p->width;
        p->count++;
        p->width = 0;
        p->rowCount[p->rows]++;
    } else {
        text = Text_FindChar(text, '>');
        return text;
    }
    text = cursor + 1;
    return text;
}

u16 Text_DecodeGlyphEscape(u8 *);

void ChoiceMenu_LayoutText(struct ChoiceMenu *p, void *window)
{
    u8 *text = Text_LookupString(Script_ParseStringRef(window) + p->stringBase);
    s32 i;
    p->count = 0;
    p->width = 0;
    for (i = 0; i < 8; i++) {
        p->rowStart[i] = 0;
        p->rowEnd[i] = 0;
        p->rowCount[i] = 0;
    }
    p->rows = 0;
    for (;;) {
        if ((s8)*text < 0)
            goto doubleCharacter;
        if (!*text)
            break;
        if (*text == '<') {
            text++;
            if (!*text)
                break;
            text = ChoiceMenu_ParseTag(p, text);
            if (!*text)
                break;
        } else if (*text == '\n') {
            p->textX = 0;
            p->width = 0;
            if (p->rows < p->maxRows) {
                p->rowEnd[p->rows] = p->count ? p->count - 1 : 0;
                p->rows++;
                if (p->rows < p->maxRows)
                    p->rowStart[p->rows] = p->count;
            }
            text++;
        } else {
            if (*text == 31) {
                u16 value = Text_DecodeGlyphEscape(text);
                if (value == 0xFFFF) {
                    p->width++;
                    p->textX++;
                    text++;
                    continue;
                }
                if (value & 0xFF00)
                    goto doubleCharacter;
                p->width++;
                p->textX++;
                text += 2;
                continue;
            }
            p->width++;
            p->textX++;
            text++;
        }
        continue;
    doubleCharacter:
        p->width += 2;
        p->textX += 2;
        text += 2;
    }
    if (p->rows < p->maxRows)
        p->rowEnd[p->rows] = p->count ? p->count - 1 : 0;
}

s32 MessageWindow_GetSoundMode(void);

s32 ChoiceMenu_Initialize(struct ChoiceMenu *p, void *window, s32 stringBase,
                          struct ChoiceMenuOptions *options)
{
    struct AnimSpriteResource *resource;
    struct SceneInputPackedPosition position;
    s32 initial;
    gChoiceMenu = p;
    resource = ScriptProc_Start(0xCB05, 0x530D);
    if (!resource)
        return -1;
    p->resource = *resource;
    ResourceHeader_Relocate(&p->resource, resource);
    p->window = window;
    p->stringBase = stringBase;
    if (options->startUnselected)
        p->selected = -1;
    else
        p->selected = options->initial;
    initial = options->initial;
    if (initial < 0)
        initial = 0;
    p->initial = initial;
    p->allowCancel = options->allowCancel;
    p->wakeDelay = 10;
    p->repeatDelay = 0;
    p->held = gPadState[0];
    p->left = options->left;
    p->top = options->top;
    p->maxWidth = options->maxWidth;
    p->maxRows = options->maxRows;
    p->delay = 2;
    position.x = 1;
    position.y = 0;
    position.z = 0;
    AnimSprite_InitLinked(&p->leftCursor, &p->resource, 73, 17, 0, 0, 60, &position);
    AnimSprite_InitLinked(&p->rightCursor, &p->resource, 74, 17, 0, 0, 60, &position);
    Memory_Copy(p->palette, p->leftCursor.palette, 32);
    p->leftCursor.palette = p->palette;
    p->rightCursor.palette = p->palette;
    if (p->window) {
        ChoiceMenu_LayoutText(p, p->window);
        ChoiceMenu_Select(p, p->selected);
        ChoiceMenu_PrintText(p);
    }
    if (!MessageWindow_GetSoundMode())
        Sound_PlaySong(263);
    return 0;
}

struct ChoiceMenu *ChoiceMenu_Create(void *window, s32 stringBase, void *callback,
                                     struct ChoiceMenuOptions *options)
{
    struct ChoiceMenu *p;
    if (gChoiceMenu)
        return 0;
    p = Task_Create(11, 0x1E8);
    if (p) {
        Task_SetCallbacks(p, ChoiceMenu_Update, ChoiceMenu_Destroy);
        p->useScript = 0;
        p->callback = callback;
        if (ChoiceMenu_Initialize(p, window, stringBase, options) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

void *Script_GetTextSourcePc(void);

s32 MessageWindow_GetTextBounds(s32 *);

struct ChoiceMenu *ChoiceMenu_CreateFromScript(void)
{
    struct ChoiceMenuOptions options;
    s32 arguments[4], defaults[4];
    void *window;
    s32 stringBase, script;
    struct ChoiceMenu *p;
    s32 i;
    if (gChoiceMenu)
        return 0;
    if (Script_SeekToKeyword('r'))
        window = Script_GetTextSourcePc();
    else
        window = 0;
    stringBase = Script_GetKeywordValue('i', 0);
    script = 0;
    if (Script_SeekToKeyword('p'))
        script = Script_GetValue();
    options.startUnselected = Script_GetKeywordValue('l', 0);
    options.initial = Script_GetKeywordValue('w', 0);
    options.allowCancel = Script_GetKeywordValue('c', 0);
    if (Script_SeekToKeyword('a')) {
        options.left = Script_GetValue();
        options.top = Script_GetValue();
        options.maxWidth = Script_GetValue();
        options.maxRows = Script_GetValue();
    } else if (!MessageWindow_GetTextBounds(defaults)) {
        options.left = defaults[0];
        options.top = defaults[1];
        options.maxWidth = defaults[2];
        options.maxRows = defaults[3];
    } else {
        options.left = 0;
        options.top = 0;
        options.maxWidth = 24;
        options.maxRows = 3;
    }
    if (Script_SeekToKeyword('A')) {
        for (i = 0; i < 4; i++) {
            if (Script_GetPc())
                arguments[i] = Script_GetValue();
            else
                arguments[i] = 0;
        }
    } else {
        for (i = 0; i < 4; i++)
            arguments[i] = 0;
    }
    p = Task_Create(11, 0x1E8);
    if (p) {
        Task_SetCallbacks(p, ChoiceMenu_Update, ChoiceMenu_Destroy);
        p->useScript = 1;
        p->script = script;
        for (i = 0; i < 4; i++)
            p->arguments[i] = arguments[i];
        if (ChoiceMenu_Initialize(p, window, stringBase, &options) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

void ChoiceMenu_ReloadFromScript(void)
{
    struct ChoiceMenu *p = gChoiceMenu;
    if (p != 0 && Script_SeekToKeyword('r')) {
        p->window = Script_GetTextSourcePc();
        p->stringBase = Script_GetKeywordValue('i', 0);
        if (Script_SeekToKeyword('w'))
            p->selected = Script_GetValue();
        if (p->window != 0) {
            ChoiceMenu_LayoutText(p, p->window);
            ChoiceMenu_Select(p, p->selected);
            ChoiceMenu_PrintText(p);
        }
    }
}
