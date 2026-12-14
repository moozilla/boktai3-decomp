#include "ui/widgets/scene_input.h"
void SceneInput_DestroyGlyphPair(struct SceneInputGlyphPair *pair)
{
    s32 i;
    for (i = 0; i < 2; i++)
        Anim_Remove(&pair->widgets[i]);
}
