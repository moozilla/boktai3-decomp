#include "global.h"
#include "ui/widgets/scene_input_navigation.h"

u32 Hud_MoveGridUp(struct SceneInputGridView *);
u32 Hud_MoveGridDown(struct SceneInputGridView *);
u32 Hud_MoveGridLeft(struct SceneInputGridView *);
u32 Hud_MoveGridRight(struct SceneInputGridView *);
u32 SceneInput_NavigateGridKeys(struct SceneInputGridView *grid, u32 keys)
{
    u32 allowed = SceneInput_ReadRepeatingDirections(grid);
    if ((allowed & 0x40) && (keys & 0x40))
        return Hud_MoveGridUp(grid);
    if ((allowed & 0x80) && (keys & 0x80))
        return Hud_MoveGridDown(grid);
    if ((allowed & 0x20) && (keys & 0x20))
        return Hud_MoveGridLeft(grid);
    if ((allowed & 0x10) && (keys & 0x10))
        return Hud_MoveGridRight(grid);
    return 0;
}
