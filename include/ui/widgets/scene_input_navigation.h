#ifndef GUARD_SCENE_INPUT_NAVIGATION_H
#define GUARD_SCENE_INPUT_NAVIGATION_H
#include "ui/widgets/scene_input.h"
/* Navigation view of the same grid storage used by scene_input_grid.h.
 * Physical axes follow the directional-key dispatcher; cells are column-major. */
/* A selection grid of 9 columns of 4 cells: the shop's catalog (columns 0-3), inventory (4-7)
 * and side buttons (8); the storage screen and the pause inventory use the same shape. Each cell
 * holds the slot it selects, or -1. */
struct SceneInputGrid {
    u8 kind, cursorX, cursorY, selection;
    u8 savedX, savedY;
    u8 savedSelection; /* also the fallback cell SceneInput_RebuildGrid fills in */
    u8 flags, repeat;
    u8 unknown9[2], repeatTimer;
    s8 cells[9][4];
};
s8 SceneInput_GetGridSelection(struct SceneInputGrid *);
u32 SceneInput_GetNavigationKeys(struct SceneInputGrid *);
u32 SceneInput_ReadRepeatingDirections(struct SceneInputGrid *);
u32 SceneInput_MoveUp(struct SceneInputGrid *);
u32 SceneInput_MoveDown(struct SceneInputGrid *);
u32 SceneInput_MoveLeft(struct SceneInputGrid *);
u32 SceneInput_MoveRight(struct SceneInputGrid *);
void SceneInput_SetGridFlags(struct SceneInputGrid *, u32);
#endif
