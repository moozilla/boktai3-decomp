#ifndef GUARD_MODIFIER_LIST_H
#define GUARD_MODIFIER_LIST_H
#include "engine/engine.h"
struct ModifierRecord {
    s32 order : 8;
    u32 kind : 8;
    u32 amount : 16;
    u8 extra;
    u8 unknown5[3];
};
/* Source table view; successive records start eight bytes apart. */
struct ModifierSourceList {
    u8 unknown0[0x20];
    u8 id, kind;
    u16 amount;
    u8 extra;
    u8 unknown25[0xbb];
    s32 count;
};
struct StatModifierOwnerStats {
    u8 unknown0[0x5c];
    s32 threshold;
    u8 unknown60[4];
    s32 current;
};
struct StatModifierOwner {
    u8 unknown0[0x18];
    struct StatModifierOwnerStats stats;
    u8 unknown80[0x879];
    u8 mode;
};
struct StatModifierState {
    struct ModifierRecord record;
    u8 enabled;
    u8 unknown9[3];
    struct StatModifierOwner *owner;
};
struct StatModifier {
    s32 (*callback)(struct StatModifier *, s32);
    struct StatModifierState state;
};
/* Current/pending stat snapshot, 0x28 bytes. Numeric kind names are tentative. */
struct ModifierSelection {
    s16 values0[5]; /* +0x00: first source pair, then second source kinds 0/7/6. */
    s16 count, capacity;
    s16 valuesE[5]; /* +0x0E: third source triple, then fourth source pair. */
    u32 mask;
    s16 sourceIds[4];
    s16 selectedId, secondaryId;
};
struct ModifierGraphicsResource {
    u32 words[8];
};
struct ModifierDisplayObject {
    u8 unknown0[8];
    u32 flags;
    u8 unknownC[0xe];
    u8 attribute1A;
    u8 unknown1B[5];
    s16 x, y, z;
    u8 unknown26[0x14];
    u16 tile;
    u8 unknown3C[0xc];
    u16 *palette; /* 32-byte graphic entry; palette interpretation is tentative. */
    u8 unknown4C[0x14];
};
/* Five display parts share storage with preview metadata at 0xD2. */
struct CharacterPreviewModel {
    union {
        struct ModifierDisplayObject parts[5];
        struct {
            u8 unknown0[0xD2];
            u16 kind;
        } metadata;
    } view;
    struct ModifierGraphicsResource resource; /* +0x1E0 */
    void *data;                               /* +0x200 */
    u8 unknown204[0xC];
    u16 activePalette[16], normalPalette[16];
    u8 primaryAppearance, secondaryAppearance;
    s8 playerIndex;
};
struct CharacterPreviewPalette {
    s32 pendingDamage, damageType;
    u8 unknown8[4];
    const u8 *flashPalette, *normalPalette;
    u8 framesRemaining, unknown15;
    u16 paletteId;
    struct CharacterPreviewModel *target;
};
struct ModifierCursor {
    s8 category, index;
    u8 unknown2[2];
};
union ModifierCursorWord {
    struct ModifierCursor cursor;
    u32 word;
};
/* Sixteen colors followed by a two-frame rotation timer. */
struct CharacterPaletteCycle {
    u16 colors[16], timer;
};
enum {
    MODIFIER_WINDOW_MAIN,
    MODIFIER_WINDOW_DETAIL,
    MODIFIER_WINDOW_LIST_FIRST,
    MODIFIER_WINDOW_COUNT = MODIFIER_WINDOW_LIST_FIRST + 6
};

/* Observed layout through 0x1088, the size allocated by 08042158.
 * Preview drawing storage remains opaque within previewResources. */
struct ModifierMenu {
    struct Task task;
    s32 state, mode;
    union ModifierCursorWord choice;
    union ModifierCursorWord savedChoices[3];
    u32 stateFrame;
    void *backgroundResource;
    void *tilemap;
    struct CharacterPaletteCycle paletteCycle;
    void *backgroundScript; /* 0x60: background setup resource, distinct from the close script. */
    u32 dirtyFlags;
    struct ModifierSelection current, pending;
    void *script;
    const u8 *textSources[13];
    s32 windowIds[MODIFIER_WINDOW_COUNT];
    u8 inputDelay;
    u8 specialHeader;
    u8 unknown112[2];
    u8 changed;
    u8 errorFlash;
    u8 textReleased, colorCycle;
    u16 palette[16]; /* copied as 16 halfwords by 08217DB4; interpretation tentative. */
    u8 modeRepeat, indexRepeat, categoryRepeat, unknown13B;
    struct ModifierGraphicsResource graphicsA, graphicsB;
    struct ModifierDisplayObject displays[18];
    u8 previewResources[0x48];            /* +0x83C: preview drawing storage. */
    u8 previewStyle[0x5b0];               /* +0x884: preview style and drawing storage. */
    struct CharacterPreviewModel preview; /* +0xE34 */
};
/* Prefix observed through the menu cancellation check; gameplay identity tentative. */
struct ModifierMenuActor {
    u8 unknown0[0x18];
    s16 id;
    u8 unknown1A[2];
    u8 active;
};
struct ModifierPreviewOrigin {
    s32 x : 16;
    s32 y : 16;
    s32 z : 16;
};
struct ModifierItemInfo {
    u8 id, kind;
    u16 value2, value4, value6, value8;
};
/* Eight-byte second-source lookup result; widths follow FC34 loads. */
struct ModifierByteSourceInfo {
    u8 id, kindZero, kindSeven, capacity;
    u16 kindSix;
    u8 unknown6[2];
};
s32 ScriptRecord_FindModifierRecord(struct ModifierRecord *, s32);
#endif
