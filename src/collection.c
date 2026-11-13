#include "collection.h"
#include "game_state.h"
#include "render.h"
#include "display_sprite_playback.h"
#include "input.h"

u32 Collection_GetPageEntryCount(u32 i)
{
    return gUnk_08613FB4[i];
}

/* Collection_SetEntryUnlocked: Sets the indexed bit in the persistent collection unlock mask */

void Collection_SetEntryUnlocked(s32 bit)
{
    gGameState->flags728 |= 1 << bit;
}

u32 Collection_IsEntryUnlocked(u32 i)
{
    return gGameState->flags728 & (1 << i);
}

void Collection_UnlockEntryFromScript(void)
{
    if (Script_SeekToKeyword(0x69)) {
        u32 v = Script_GetValue();
        u32 *q = &gGameState->flags728;
        *q = *q | (1 << v);
    }
}

s32 Collection_CountUnlockedEntries()
{
    s32 n = 0;
    s32 i = 0;
    s32 v = (s32)gGameState->flags728;
    do {
        if ((v >> i) & 1)
            n++;
        i++;
    } while (i <= 0x1a);
    return n;
}

u32 Collection_IsComplete(void)
{
    s32 v = Collection_CountUnlockedEntries();
    u32 r = 0;
    if (v > 26)
        r = 1;
    return r;
}

/* Tentative: bit 0 hides an entry display outside the unlocked current page. */

s32 Collection_UpdateEntryVisibility(struct CollectionMenu *menu)
{
    u32 hidden = 1;
    struct ContactSwarmSprite *entry = menu->entries;
    s32 i;

    for (i = 26; i >= 0; i--) {
        entry->flags |= hidden;
        entry++;
    }
    for (i = menu->page * 10; i < menu->page * 10 + 10; i++) {
        if (Collection_IsEntryUnlocked(i))
            menu->entries[i].flags &= ~1;
        if (i > 25)
            break;
    }
    return 0;
}

s32 Collection_UpdateCountDigits(struct CollectionMenu *p)
{
    s32 unlocked = Collection_CountUnlockedEntries(p), unlockedTens = Div(unlocked, 10),
        unlockedOnes = Mod(unlocked, 10), totalTens = Div(27, 10), totalOnes = Mod(27, 10);
    Anim_LoadKeyframe(&p->countDigits[0], &p->resource, (u16)unlockedTens, 0);
    Anim_LoadKeyframe(&p->countDigits[1], &p->resource, (u16)unlockedOnes, 0);
    Anim_LoadKeyframe(&p->countDigits[2], &p->resource, (u16)totalTens, 0);
    Anim_LoadKeyframe(&p->countDigits[3], &p->resource, (u16)totalOnes, 0);
    return 0;
}

u32 Collection_UpdatePageIndicator(struct CollectionMenu *p)
{
    Anim_LoadKeyframe(&p->pageIndicator, &p->resource, (u16)(*(u16 *)&p->page + 0x59), 0);
    return 0;
}

s32 Collection_UpdateCursor(struct CollectionMenu *p)
{
    p->cursor.position.x = p->column * 40;
    p->cursor.position.y = p->row * 40;
    Anim_LoadKeyframe(&p->cursor, &p->resource, 0x58, 0);
    return 0;
}

void Collection_UpdateHighlightPulse(struct CollectionMenu *arg)
{
    struct CollectionMenu *p = arg;
    s32 v = p->pulseFrame;
    u32 out = 0x1f;
    do {
        if (v > 9) {
            out = 0x1b;
            if (v > 0x11) {
                out = 0x12;
                if (v > 0x19) {
                    out = 10;
                    if (v > 0x21) {
                        out = 0x1b;
                        if (v <= 0x29) {
                            out = 0x12;
                        }
                    }
                }
            }
        }
        (*(u16 *)&p->pulseFrame)++;
        if ((p->pulseFrame) > 0x31) {
            *(u16 *)&p->pulseFrame = 0;
        }
    } while (0);
    p->cursorColors[12] = out;
}

u32 Collection_UpdateSelectedEntryText(struct CollectionMenu *p)
{
    s16 *idx = (s16 *)&p->selectedEntry;
    if (Collection_IsEntryUnlocked(*idx)) {
        s32 *obj = &p->textWindow;
        u32 v;
        s32 t;
        TextWindow_SetScript(*obj, p->nameScript);
        TextWindow_Refresh(*obj, *idx);
        TextWindow_StartPlayback(*obj);
        ScrollingDialogue_ClearScript();
        v = Script_ParseStringRef(p->descriptionScript);
        t = *idx;
        t = v - -t; /* keeps the add's operand order (v + t) */
        ScrollingDialogue_SetScript(Text_LookupString(t));
    } else {
        s32 *obj = &p->textWindow;
        u32 v;
        s32 t;
        TextWindow_SetScript(*obj, p->nameScript);
        TextWindow_Refresh(*obj, 27);
        TextWindow_StartPlayback(*obj);
        ScrollingDialogue_ClearScript();
        v = Script_ParseStringRef(p->lockedDescriptionScript);
        t = *idx;
        t = v - -t; /* keeps the add's operand order (v + t) */
        ScrollingDialogue_SetScript(Text_LookupString(t));
    }
    return 0;
}

void Collection_LoadPageBackground(struct CollectionMenu *p)
{
    u32 size;
    s32 max, count, row;
    struct BackgroundLayer *tile;
    Bg_ClearTilemap(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    Bg_ClearTilemap(2);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    Bg_ClearTilemap(3);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    {
        u8 *res = ScriptProc_Start(0xc091, 0x3536);
        p->backgroundMap = res;
        size = 16;
        Bg_SetupLayers(2, 0, res, 0, 0, 1, &size);
    }
    Bg_SetPriority(3, 3);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    CpuSet(((struct CollectionPalette *)ScriptProc_Start(0x92b3, 0x204))->colors, gBgPaletteBuffer,
           0x100);
    count = 0;
    max = Collection_GetPageEntryCount(p->page);
    row = 0;
    tile = &gBgRecords[3];
    do {
        int next = row + 1;
        int x = 3, y = row * 5, i = 4;
        do {
            tile->width = 16;
            tile->x = 0;
            tile->y = 0;
            count++;
            if (count > max)
                sub_08215EB4(3, x, y + 3, 4, 4, 1, 0, 2);
            x += 5;
            i--;
        } while (i >= 0);
        row = next;
    } while (row <= 1);
}

s32 Collection_RefreshPage(struct CollectionMenu *s)
{
    Collection_LoadPageBackground(s);
    Collection_UpdateEntryVisibility(s);
    Collection_UpdateCursor(s);
    Collection_UpdateCountDigits(s);
    Collection_UpdatePageIndicator(s);
    Collection_UpdateSelectedEntryText(s);
    return 0;
}

u32 Collection_RefreshSelection(struct CollectionMenu *a)
{
    Collection_UpdateCursor(a);
    Collection_UpdateCountDigits(a);
    Collection_UpdateSelectedEntryText(a);
    return 0;
}

u32 CollectionMenu_IsValidGridPosition(u32 a, s32 b, s32 c)
{
    if (a <= 4 && b >= 0 && b <= 1) {
        if ((s32)(c * 10 + b * 5 + a) <= 26)
            return 1;
    }
    return 0;
}

void CollectionMenu_FinalizeState(struct CollectionMenu *unused)
{
}

extern const u32 gUnk_0824FEB4[30];

extern const u32 gUnk_0824FF2C[27];

void *memcpy(void *, const void *, u32);

s32 Mod(s32, s32);

/* Tentative: builds the collection menu widgets and the 27 entry sprites. */

void CollectionMenu_InitGraphics(struct CollectionMenu *m)
{
    u32 sequences[30];
    u32 palettes[27];
    struct SceneInputResource *res;
    struct ContactPosition pos;
    s32 i;

    memcpy(sequences, gUnk_0824FEB4, sizeof(sequences));
    memcpy(palettes, gUnk_0824FF2C, sizeof(palettes));
    res = ScriptProc_Start(0xcb05, 0xe2ab);
    m->resource = *res;
    ResourceHeader_Relocate(&m->resource, res);
    Widget_InitLinked(&m->background, &m->resource, 0x56, 0x10, 0, 0, 0, 0);
    Widget_InitLinked(&m->cursor, &m->resource, 0x58, 0x10, 0, 0, 0, 0);
    Widget_InitLinked(&m->completionBadge, &m->resource, 0x3e, 0x10, 0, 0, 0, 0);
    if (!Collection_IsComplete())
        m->completionBadge.flags |= 1;
    pos.x = 0xb8;
    pos.y = 0x68;
    pos.z = 0;
    for (i = 0; i < 4; i++) {
        Widget_InitLinked(&(&m->countDigits[0])[i], &m->resource, 0, 0x10, 0, 0, 0, &pos);
        pos.x += 8;
        if (i == 1)
            pos.x += 8;
    }
    Widget_InitLinked(&m->pageIndicator, &m->resource, 0x59, 0x10, 0, 0, 0, 0);
    pos.x = 0x18;
    pos.y = 0x18;
    for (i = 0; i < 27; i++) {
        struct ContactSwarmSprite *s;
        struct CollectionMenu *c = m;

        AnimData_Load(&(&m->graphics[0])[i], 0x593a);
        Sprite_Init(&(&m->entries[0])[i], &(&m->graphics[0])[i], 0x11);
        *(u16 *)&c->entries[i].position.x = pos.x;
        *(u16 *)&c->entries[i].position.y = pos.y;
        *(u16 *)&c->entries[i].position.z = 0;
        c->entries[i].priority = 1;
        m->sequenceResource = ScriptProc_Start(0x922e, 0x4bbf);
        Anim_SetSequence(&m->sequence, m->sequenceResource, (u16)sequences[i], 0, 0);
        s = (struct ContactSwarmSprite *)(&(&m->entries[0])[i]);
        PlayerCue_StepSequenceEnded(s, (struct DisplaySequenceState *)(&m->sequence));
        {
            s32 field = (u32)&((struct CollectionMenu *)0)->entries[0].animData;
            s32 off = i * sizeof(struct ContactSwarmSprite);
            AnimData_SelectPaletteBank(*(void **)((u8 *)m + field + off), palettes[i] + 0x1f7);
        }
        if (Mod(i, 10) == 4) {
            pos.x = 0x18;
            pos.y += 0x28;
        } else {
            pos.x += 0x28;
        }
        if (Mod(i, 10) == 9) {
            pos.x = 0x18;
            pos.y = 0x18;
        }
    }
    CpuSet(m->cursor.palette, &m->cursorColors, 0x10);
    m->cursor.palette = &m->cursorColors;
    {
        s32 v = 0xe010;
        m->cursor.paletteBank = v;
    }
}

void Sprite_Remove(void *);

void Anim_Remove(void *);

void CollectionMenu_DestroyGraphics(struct CollectionMenu *s)
{
    struct ContactSwarmSprite *obj = (struct ContactSwarmSprite *)(&s->entries[0]);
    struct SceneInputWidget *p;
    void *a, *b;
    int i = 26;
    do {
        Sprite_Remove(obj);
        obj++;
        i--;
    } while (i >= 0);
    a = &s->cursor;
    b = &s->background;
    p = (struct SceneInputWidget *)(&s->countDigits[0]);
    i = 3;
    do {
        Anim_Remove(p);
        p++;
        i--;
    } while (i >= 0);
    Anim_Remove(&s->pageIndicator);
    Anim_Remove(&s->completionBadge);
    Anim_Remove(a);
    Anim_Remove(b);
}

void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);

/* Tentative: L/R change page, d-pad moves the cursor, B closes the menu.
 * Declared s32 with no return statement: the original leaves r0 live. */

s32 CollectionMenu_Update(struct CollectionMenu *m)
{
    u32 pageChanged = 0;
    u32 moved = 0;

    if (m->exiting == 0) {
        if (gPadState[1] & 0x200) {
            if (--m->page < 0)
                m->page = 2;
            m->column = moved;
            m->row = moved;
            Sound_PlaySong(0x10a);
            pageChanged = 1;
        } else if (gPadState[1] & 0x100) {
            if (++m->page > 2)
                m->page = moved;
            m->column = moved;
            m->row = moved;
            Sound_PlaySong(0x10a);
            pageChanged = 1;
        }
        if ((gPadState[1] & 0x40) &&
            (CollectionMenu_IsValidGridPosition(m->column, m->row - 1, m->page))) {
            m->row--;
            moved = 1;
            Sound_PlaySong(0xdc);
        } else if ((gPadState[1] & 0x80) &&
                   (CollectionMenu_IsValidGridPosition(m->column, m->row + 1, m->page))) {
            m->row++;
            moved = 1;
            Sound_PlaySong(0xdc);
        } else if ((gPadState[1] & 0x20) &&
                   (CollectionMenu_IsValidGridPosition(m->column - 1, m->row, m->page))) {
            m->column--;
            moved = 1;
            Sound_PlaySong(0xdc);
        } else if ((gPadState[1] & 0x10) &&
                   (CollectionMenu_IsValidGridPosition(m->column + 1, m->row, m->page))) {
            m->column++;
            moved = 1;
            Sound_PlaySong(0xdc);
        }
        if (gPadState[1] & 2) {
            ScreenTransition_SendCommand(1, m->fadeShift, 4, 4, 4, 0xffff, 0);
            m->exiting = 1;
            Sound_PlaySong(0x119);
        }
    }
    if (pageChanged || moved) {
        u16 idx = m->page * 10 + m->row * 5 + m->column;
        m->selectedEntry = idx;
    }
    if (pageChanged)
        Collection_RefreshPage(m);
    if (moved)
        Collection_RefreshSelection(m);
    if (m->exiting) {
        if (m->fadeTimer > 1 << m->fadeShift) {
            if (m->exitScript)
                Script_Call(m->exitScript, 0);
            Task_Kill(m);
        }
        m->fadeTimer++;
    } else {
        Collection_UpdateHighlightPulse(m);
    }
}

u32 CollectionMenu_OnTaskDestroy(struct CollectionMenu *a)
{
    CollectionMenu_DestroyGraphics(a);
    CollectionMenu_FinalizeState(a);
}

s32 Script_SeekToKeyword(s32);

void *Script_GetTextSourcePc(void);


s32 TextWindow_Create(u32, u32, u32, u32);

void ScrollingDialogue_RequestShow(void);

void ScrollingDialogue_ClearScript(void);

s32 CollectionMenu_Init(struct CollectionMenu *s, void *unused)
{
    u32 zero = 0, four;
    s16 *p;
    void *v;
    s->unknown20 = zero;
    s->page = zero;
    s->unknownB82 = zero;
    p = &s->fadeShift;
    four = 4;
    *p = four;
    s->exiting = zero;
    s->selectedEntry = zero;
    Collection_LoadPageBackground(s);
    CollectionMenu_InitGraphics(s);
    if (!Script_SeekToKeyword(0x6d))
        goto fail;
    if (!(s->descriptionScript = Script_GetTextSourcePc()))
        goto fail;
    if (!Script_SeekToKeyword(0x6e))
        goto fail;
    if (!(s->nameScript = Script_GetTextSourcePc()))
        goto fail;
    if (!Script_SeekToKeyword(0x68))
        goto fail;
    if ((s->lockedDescriptionScript = Script_GetTextSourcePc()))
        goto success;
fail:
    return -1;
success:
    s->exitScript = Script_GetKeywordValue(0x65, 0);
    Collection_UpdateEntryVisibility(s);
    Collection_UpdateCountDigits(s);
    Collection_UpdatePageIndicator(s);
    s->textWindow = TextWindow_Create(1, 0x10, 0x1d, 4);
    ScrollingDialogue_RequestShow();
    ScrollingDialogue_ClearScript();
    Collection_UpdateSelectedEntryText(s);
    ScreenTransition_SendCommand(0, *p, 4, 4, four, 0xffff, zero);
    Sound_PlaySong(0x118);
    return 0;
}

void *CollectionMenu_Create(void *a)
{
    void *p = Task_Create(8, sizeof(struct CollectionMenu));
    if (p != 0) {
        Task_SetCallbacks(p, CollectionMenu_Update, CollectionMenu_OnTaskDestroy);
        if (CollectionMenu_Init(p, a) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}
