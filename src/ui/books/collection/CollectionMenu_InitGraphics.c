#include "global.h"
#include "engine/video/display_sprite_playback.h"
#include "ui/books/collection.h"

static const u32 sCollectionMenuSequences[30] = {
    0,   0x1C, 3,   4,    5,    0x1A, 0x17, 7,    8,    6,    9,    0xA,  0xB,  0xC,  0xD,
    0xE, 0x18, 0xF, 0x10, 0x12, 0x13, 0x14, 0x15, 0x16, 0x11, 0x19, 0x1E, 0x1B, 0x1D, 0x1D};
static const u32 sCollectionMenuPalettes[27] = {0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                                2, 0, 0, 0, 0, 0, 4, 1, 0, 0, 0, 1, 3};

void *memcpy(void *, const void *, u32);

/* Tentative: builds the collection menu widgets and the 27 entry sprites. */
void CollectionMenu_InitGraphics(struct CollectionMenu *menu)
{
    u32 sequences[30];
    u32 palettes[27];
    struct AnimSpriteResource *resource;
    struct ContactPosition position;
    s32 i;

    memcpy(sequences, sCollectionMenuSequences, sizeof(sequences));
    memcpy(palettes, sCollectionMenuPalettes, sizeof(palettes));
    resource = ScriptProc_Start(0xcb05, 0xe2ab);
    menu->resource = *resource;
    ResourceHeader_Relocate(&menu->resource, resource);
    AnimSprite_InitLinked(&menu->background, &menu->resource, 0x56, 0x10, 0, 0, 0, 0);
    AnimSprite_InitLinked(&menu->cursor, &menu->resource, 0x58, 0x10, 0, 0, 0, 0);
    AnimSprite_InitLinked(&menu->completionBadge, &menu->resource, 0x3e, 0x10, 0, 0, 0, 0);
    if (!Collection_IsComplete())
        menu->completionBadge.flags |= 1;
    position.x = 0xb8;
    position.y = 0x68;
    position.z = 0;
    for (i = 0; i < 4; i++) {
        AnimSprite_InitLinked(&menu->countDigits[i], &menu->resource, 0, 0x10, 0, 0, 0, &position);
        position.x += 8;
        if (i == 1)
            position.x += 8;
    }
    AnimSprite_InitLinked(&menu->pageIndicator, &menu->resource, 0x59, 0x10, 0, 0, 0, 0);
    position.x = 0x18;
    position.y = 0x18;
    for (i = 0; i < 27; i++) {
        AnimData_Load(&menu->graphics[i], 0x593a);
        Sprite_Init(&menu->entries[i], &menu->graphics[i], 0x11);
        menu->entries[i].position.x = position.x;
        menu->entries[i].position.y = position.y;
        menu->entries[i].position.z = 0;
        menu->entries[i].priority = 1;
        menu->sequenceResource = ScriptProc_Start(0x922e, 0x4bbf);
        Anim_SetSequence(&menu->sequence, menu->sequenceResource, (u16)sequences[i], 0, 0);
        PlayerCue_StepSequenceEnded((struct ContactSwarmSprite *)&menu->entries[i],
                                    &menu->sequence);
        AnimData_SelectPaletteBank(menu->entries[i].resource, palettes[i] + 0x1f7);
        if (Mod(i, 10) == 4) {
            position.x = 0x18;
            position.y += 0x28;
        } else {
            position.x += 0x28;
        }
        if (Mod(i, 10) == 9) {
            position.x = 0x18;
            position.y = 0x18;
        }
    }
    CpuSet(menu->cursor.palette, menu->cursorColors, 0x10);
    menu->cursor.palette = menu->cursorColors;
    menu->cursor.paletteBank = 0xe010;
}
