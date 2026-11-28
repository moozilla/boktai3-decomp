#include "ui/widgets/scene_input.h"
void SceneInput_GetGridPosition(struct SceneInputPosition *position, s32 index)
{
    if (index <= 15) {
        position->x = (index & 3) * 24 + 112;
        position->y = (index >> 2) * 24 + 32;
    } else if (index <= 23) {
        s32 slot = index - 16;
        position->x = (slot & 3) * 24 + 8;
        position->y = (slot >> 2) * 24 + 32;
    } else if (index == 24) {
        position->x = 216;
        position->y = 104;
    } else if (index == 25) {
        position->x = 216;
        position->y = 80;
    } else {
        position->x = 216;
        position->y = 32;
    }
}
