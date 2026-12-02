#ifndef GUARD_NAME_ENTRY_H
#define GUARD_NAME_ENTRY_H

#include "ui/title/text_entry_widget.h"
#include "engine/task.h"

/* Wide glyphs for the default player name, Jango, in display order. */
enum {
    PLAYER_NAME_JANGO_JI = 0x80A2,
    PLAYER_NAME_JANGO_SMALL_YA = 0x8098,
    PLAYER_NAME_JANGO_N = 0x8091,
    PLAYER_NAME_JANGO_GO = 0x809F
};

/* The blank glyph's offset from a keyboard page's first string. */
#define NAME_ENTRY_BLANK_STRING 0x54

/* Script parameters of the name-entry screen; the comments give the keyword of each. */
struct NameEntryParams {
    u8 *pageStrings;    /* 'k' */
    u8 *altPageStrings; /* 'h' */
    u32 confirmScript;  /* 'o' */
    u32 cancelScript;   /* 'c' */
    u32 mode;           /* 'p' */
    u32 fadeShift;      /* 'f' */
};

/* Keyboard keys after the characters. */
#define NAME_ENTRY_KEY_TOGGLE_PAGE 0x55
#define NAME_ENTRY_KEY_END 0x56

struct NameEntryTask {
    struct Task task;
    struct TextEntryWidget widgets[6];
    s32 characterPage; /* 0x348: active keyboard character page */
    s32 selection; /* 0x34C: keyboard key; 0x55 page toggle, 0x56 End */
    s32 position;  /* 0x350: cursor position in the name */
    void *bg;
    u16 verticalHistory, horizontalHistory;
    s32 verticalRepeat, horizontalRepeat;
    s16 state, result;
    s32 timer, fadeShift;
    u32 slot;      /* 0x370 */
    u8 name[0x10]; /* 0x374 */
    u8 unknown384[0x10];
    const u8 *initialName;
    u16 *savedCursorPalette, *savedKeyPalette;
    u16 keyColors[16], cursorColors[16];
    u8 highlightPulseState[4];
};

s32 NameEntry_Initialize(struct NameEntryTask *);
void TextEntry_CopyInitialName(struct NameEntryTask *, u8 *);

typedef char NameEntryTaskSizeCheck[sizeof(struct NameEntryTask) == 0x3E4 ? 1 : -1];

#endif
