#include "ui/widgets/scene_input_navigation.h"
void SceneInput_PositionCursor(struct SceneInputGrid *grid, struct AnimSprite *animSprite)
{
    SceneInput_GetGridPosition(&animSprite->position, grid->selection);
}
