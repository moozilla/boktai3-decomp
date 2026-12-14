#ifndef GUARD_SCENE_INPUT_PANEL_H
#define GUARD_SCENE_INPUT_PANEL_H
/* Tentative display owner for the nine-column scene-input grid. */
#include "ui/widgets/scene_input.h"
#include "engine/video/render.h"
#include "engine/task.h"
struct SceneInputPanelDrawable {
    u32 flags;
    u8 unknown4[3], priority;
    u8 unknown8[8];
    u16 frame;
    u8 unknown12[0xA];
    struct ContactPosition position;
    u8 unknown24[8];
    u8 graphics[0x1C];
};
/* SceneInputPanel.sprites, by role. One array: the shop hides an inventory cell as
 * sprites[SCENE_PANEL_INVENTORY + slot] (the index is added before it is scaled, which named
 * arrays do not reproduce), and Shop_DestroyController releases all 69 in one loop. Roles are read from SceneInputPanel_InitWidgets and the shop's readers. */
enum SceneInputPanelSprite {
    SCENE_PANEL_INDICATOR,                            /* mode banner (animation by shop kind) */
    SCENE_PANEL_PAGE_LEFT,                            /* blink while pages can turn (guess: L) */
    SCENE_PANEL_PAGE_RIGHT,                           /* (guess: R) */
    SCENE_PANEL_PROMPT,                               /* yes/no choice (SceneInput_BeginChoice) */
    SCENE_PANEL_MODE,                                 /* mode menu (animation by shop kind) */
    SCENE_PANEL_INVENTORY,                            /* 16 cells: the player's 4x4 inventory */
    SCENE_PANEL_CATALOG = SCENE_PANEL_INVENTORY + 16, /* 8 cells: one catalog page, 4x2 */
    SCENE_PANEL_BUTTONS = SCENE_PANEL_CATALOG + 8,    /* 4 side buttons at x 216 */
    SCENE_PANEL_BANNER = SCENE_PANEL_BUTTONS + 4,     /* description banner at y 128 */
    SCENE_PANEL_CURSOR,                               /* grid cursor (SceneInput_PositionCursor) */
    SCENE_PANEL_SOURCE_CURSOR,                        /* marks the cell a move started from */
    SCENE_PANEL_MODE_CURSOR,                          /* mode menu cursor */
    SCENE_PANEL_HEADING,                              /* inventory heading (animation by kind) */
    SCENE_PANEL_METER_MARK,                           /* marker on the meter (SetMeterGlyph) */
    SCENE_PANEL_METER,                                /* meter frame (0x67) */
    SCENE_PANEL_METER_LABEL,                          /* meter label (0x68 + kind) */
    SCENE_PANEL_EQUIPPED_MARKS,                       /* 8: the cell of each equipped slot */
    SCENE_PANEL_NUMBER_LABEL = SCENE_PANEL_EQUIPPED_MARKS + 8, /* SceneHud_ShowFourDigits */
    SCENE_PANEL_NUMBER_DIGITS,                                 /* 4 small digits after it */
    SCENE_PANEL_COMPARISON =
        SCENE_PANEL_NUMBER_DIGITS + 4, /* 5 rows of 3 digits (Shop_InitPanel) */
    SCENE_PANEL_SPRITE_COUNT = SCENE_PANEL_COMPARISON + 5 * 3
};

struct SceneInputPanel {
    struct Task task; /* the shop's task (Shop_Create*) */
    void *backgroundResource;
    const u8 *labelResource;
    struct AnimSpriteResource widgetResource, gridResource;
    struct SceneInputPanelDrawable drawable;
    struct AnimSprite sprites[SCENE_PANEL_SPRITE_COUNT];
};
struct SceneInputHighlight {
    u16 colors[16];
    u8 phase;
};
void SceneInputPanel_ResetHighlights(struct SceneInputPanel *, struct SceneInputHighlight *);
void Anim_RestartSequence(struct DisplaySequenceState *, void *, u32, u32, u32);
void SceneInputPanel_InitWidgets(struct SceneInputPanel *, s32);
void SceneInputPanel_InitBackground(struct SceneInputPanel *, s32, u32);
#endif
