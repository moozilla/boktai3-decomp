#include "engine/engine.h"
#include "scene/collision/scene_stimulus_untagged.h"

void SceneStimulus_AddFromScript(void)
{
    u16 x;
    u16 z;
    u16 id;
    u8 flags;

    if (Script_SeekToKeyword('p')) {
        x = Script_GetPc() ? Script_GetValue() : 0;
        z = Script_GetPc() ? Script_GetValue() : 0;
    } else {
        x = 0;
        z = 0;
    }
    id = Script_GetKeywordValue('r', 0);
    flags = Script_GetKeywordValue('f', 1);
    SceneStimulus_PostUntagged(x, z, id, 0, flags);
}
