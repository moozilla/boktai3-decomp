#ifndef GUARD_SCENE_INPUT_PANEL_H
#define GUARD_SCENE_INPUT_PANEL_H
/* Tentative display owner for the nine-column scene-input grid. */
#include "ui/widgets/scene_input.h"
#include "engine/video/render.h"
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
struct SceneInputPanel {
    u8 unknown0[0x18];
    void *backgroundResource;
    const u8 *labelResource;
    struct AnimSpriteResource widgetResource, gridResource;
    struct SceneInputPanelDrawable drawable;
    struct AnimSprite indicator, valueA, valueB, prompt, mode;
    struct AnimSprite primary[16], secondary[8], buttons[4];
    struct AnimSprite banner, compareA, category, modeCursor;
    struct AnimSprite heading, valueLabel, glyph, meterGlyph;
    struct AnimSprite digits[8], numericLabel, smallDigits[4];
};
struct SceneInputHighlight {
    u16 colors[16];
    u8 phase;
};
void SceneInputPanel_ResetHighlights(struct SceneInputPanel *, struct SceneInputHighlight *);
extern const u16 gSceneInputPanelIndicatorAnimations[], gSceneInputPanelModeAnimations[], gSceneInputPanelPaletteBanks[], gSceneInputPanelSequences[],
    gSceneInputPanelHeadingAnimations[];
extern const u32 gSceneInputPanelGraphicsResources[];
void Anim_RestartSequence(struct DisplaySequenceState *, void *, u32, u32, u32);
void SceneInputPanel_InitWidgets(struct SceneInputPanel *, s32);
void SceneInputPanel_InitBackground(struct SceneInputPanel *, s32, u32);
#endif
