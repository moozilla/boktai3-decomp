#include "ui/town/shop.h"
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
s32 Shop_DestroyController(struct Shop *owner)
{
    s32 i;
    Sprite_Remove(&owner->display.drawable);
    for (i = 0; i < SCENE_PANEL_SPRITE_COUNT; i++)
        Anim_Remove(&owner->display.sprites[i]);
    SceneInput_DestroyMarkerPair(&owner->transition);
    SceneInput_DestroyGlyphPair(&owner->modeGlyphs);
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
    return 0;
}
