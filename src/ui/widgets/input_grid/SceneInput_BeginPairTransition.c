#include "ui/widgets/scene_input_grid.h"
void SceneInput_BeginPairTransition(struct SceneInputPair *pair, const u32 *enabled,
                                    const struct SceneInputPosition *starts,
                                    const struct SceneInputPosition *targets, const u32 *frames,
                                    const u32 *unused, u32 duration)
{
    s32 i;
    for (i = 0; i < 2; i++) {
        if (!enabled[i])
            pair->widgets[i].flags |= 1;
        else {
            pair->widgets[i].flags &= ~1;
            Anim_LoadKeyframe(&pair->widgets[i], pair, (u16)frames[i], 1);
            pair->widgets[i].position = *(const struct ContactPosition *)&starts[i];
            pair->targets[i] = targets[i];
        }
    }
    pair->frame = 0;
    pair->duration = duration;
}
