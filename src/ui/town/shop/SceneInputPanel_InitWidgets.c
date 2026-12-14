#include "ui/widgets/scene_input_panel.h"
#include "engine/video/display_sequence_step.h"
static const u16 sSceneInputPanelHeadingAnimations[] = {101, 99, 102, 99, 99};
static const u16 sSceneInputPanelIndicatorAnimations[] = {161, 160, 162, 160, 160};
static const u16 sSceneInputPanelModeAnimations[] = {164, 163, 165, 167, 166};
static const u32 sSceneInputPanelGraphicsResources[] = {0x593A, 0x593A, 0x593A, 0x593A, 0x593A};
static const u16 sSceneInputPanelPaletteBanks[] = {503, 503, 503, 503, 506};
static const u16 sSceneInputPanelSequences[] = {12, 7, 11, 17, 30};

void SceneInputPanel_InitWidgets(struct SceneInputPanel *owner, s32 mode)
{
    struct SceneInputPanel *panel = owner;
    struct SceneInputPackedPosition position;
    struct DisplaySequenceState sequence;
    struct AnimSpriteResource *source;
    void *sequenceResource;
    void *graphics;
    s32 i;
    struct AnimSpritePlayback playback;
    u8 priority;

    source = ScriptProc_Start(0xCB05, 0x5D04);
    panel->gridResource = *source;
    ResourceHeader_Relocate(&panel->gridResource, source);
    source = ScriptProc_Start(0xCB05, 0x530D);
    panel->widgetResource = *source;
    ResourceHeader_Relocate(&panel->widgetResource, source);
    playback.priority = 0;
    playback.mode = 0;
    position.x = 0;
    position.y = 0;
    position.z = 0;
    priority = playback.priority;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_INDICATOR], &panel->widgetResource,
                          sSceneInputPanelIndicatorAnimations[mode], 0x30, priority, priority, 60,
                          &position);

    sequenceResource = ScriptProc_Start(0x922E, 0x4BBF);
    graphics = panel->drawable.graphics;
    AnimData_Load(graphics, sSceneInputPanelGraphicsResources[mode]);
    AnimData_SelectPaletteBank(graphics, sSceneInputPanelPaletteBanks[mode]);
    Sprite_Init(&panel->drawable, graphics, 0x30);
    Anim_RestartSequence(&sequence, sequenceResource, sSceneInputPanelSequences[mode], 0, 0);
    DisplaySequence_StepSprite((struct DisplaySequenceSprite *)&panel->drawable, &sequence);
    panel->drawable.priority = 0;
    panel->drawable.position.x = 8;
    panel->drawable.position.y = 80;

    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_MODE], &panel->widgetResource,
                          sSceneInputPanelModeAnimations[mode], 0x30, 0, 0, 60, &position);
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_PAGE_LEFT], &panel->widgetResource, 0x41,
                          0x31, 0, 0, 60, &position);
    position.x = 8;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_PAGE_RIGHT], &panel->widgetResource, 0x42,
                          0x31, 0, 0, 60, &position);
    for (i = 0; i <= 15; i++) {
        position.x = (i & 3) * 24 + 112;
        position.y = (i >> 2) * 24 + 32;
        AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_INVENTORY + i], &panel->gridResource,
                              0x151, 0x31, 0, 0, 60, &position);
    }
    for (i = 0; i <= 7; i++) {
        position.x = (i & 3) * 24 + 8;
        position.y = (i >> 2) * 24 + 32;
        AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_CATALOG + i], &panel->gridResource, 0x151,
                              0x31, 0, 0, 60, &position);
    }
    position.x = 0;
    position.y = 128;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_BANNER], &panel->gridResource, 0x189, 0x31, 0,
                          0, 60, &position);
    position.x = 216;
    position.y = 56;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_BUTTONS + 1], &panel->gridResource, 0x192,
                          0x30, 0, 0, 60, &position);
    position.x = 216;
    position.y = 80;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_BUTTONS + 2], &panel->gridResource, 0x191,
                          0x30, 0, 0, 60, &position);
    position.x = 216;
    position.y = 32;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_BUTTONS], &panel->gridResource, 0x18F, 0x30,
                          0, 0, 60, &position);
    position.x = 216;
    position.y = 104;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_BUTTONS + 3], &panel->gridResource, 0x190,
                          0x30, 0, 0, 60, &position);
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_SOURCE_CURSOR], &panel->widgetResource, 0x4E,
                          0x31, 0, 0, 60, &position);
    position.x = 112;
    position.y = 32;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_CURSOR], &panel->widgetResource, 0x4D, 0x31,
                          0, 0, 60, &position);
    position.x = 216;
    position.y = 32;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_MODE_CURSOR], &panel->widgetResource, 0x4D,
                          0x30, 0, 0, 60, &position);
    position.x = 0;
    position.y = 0;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_HEADING], &panel->widgetResource,
                          sSceneInputPanelHeadingAnimations[mode], 0x30, 0, 0, 60, &position);
    position.x = 8;
    position.y = 0;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_METER_MARK], &panel->widgetResource, 0x40,
                          0x30, 0, 0, 60, &position);
    position.x = 0;
    position.y = 0;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_METER], &panel->widgetResource, 0x67, 0x30, 0,
                          0, 60, &position);
    position.x = 56;
    position.y = 0;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_METER_LABEL], &panel->widgetResource, 0x68,
                          0x30, 0, 0, 60, &position);
    for (i = 0; i < 8; i++)
        AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_EQUIPPED_MARKS + i],
                              &panel->widgetResource, 0x50, 0x30, 0, 0, 60, &position);
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_NUMBER_LABEL], &panel->widgetResource, 0xA9,
                          0x31, 0, 0, 60, &position);
    position.x -= 11;
    for (i = 0; i < 4; i++) {
        AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_NUMBER_DIGITS + i],
                              &panel->widgetResource, 0xAA, 0x31, 0, 0, 60, &position);
        position.x += 6;
    }
    position.x = 0;
    position.y = 0;
    AnimSprite_InitLinked(&panel->sprites[SCENE_PANEL_PROMPT], &panel->widgetResource, 0x4B, 0x11,
                          0, 0, 60, &position);
}
