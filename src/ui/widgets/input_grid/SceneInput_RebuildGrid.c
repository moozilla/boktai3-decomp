#include "ui/widgets/scene_input_grid.h"
void SceneInput_RebuildGrid(struct SceneInputGrid *grid)
{
    s32 column, row;
    for (column = 0; column < 4; column++)
        for (row = 0; row < 4; row++)
            grid->cells[row + 4][column] = -1;
    if (!SceneInput_TestGridFlags(grid, 1)) {
        for (column = 0; column < 4; column++)
            for (row = 0; row < 4; row++)
                grid->cells[row + 4][column] = column * 4 + row;
    }
    for (column = 0; column < 4; column++)
        for (row = 0; row < 4; row++)
            grid->cells[row][column] = -1;
    if (!SceneInput_TestGridFlags(grid, 2)) {
        if (grid->kind & 1) {
            if (SceneInput_TestGridFlags(grid, 0x20)) {
                for (column = 0; column < 4; column++)
                    for (row = 0; row < 4; row++)
                        grid->cells[row][column] = grid->savedSelection;
            } else {
                for (column = 0; column < 2; column++)
                    for (row = 0; row < 4; row++)
                        grid->cells[row][column] = column * 4 + row + 16;
            }
        } else {
            for (column = 0; column < 3; column++)
                for (row = 0; row < 4; row++)
                    grid->cells[row + 4][column] = column * 4 + row + 16;
            for (row = 0; row < 4; row++)
                grid->cells[row + 4][3] = row + 28;
        }
    }
    if (SceneInput_TestGridFlags(grid, 0x10)) {
        if (SceneInput_TestGridFlags(grid, 8)) {
            for (column = 0; column < 4; column++)
                grid->cells[8][column] = -1;
        } else {
            for (column = 0; column < 4; column++)
                grid->cells[8][column] = -1;
            grid->cells[8][2] = 25;
        }
    } else if (grid->kind == 1) {
        for (column = 0; column < 4; column++)
            grid->cells[8][column] = -1;
        if (!SceneInput_TestGridFlags(grid, 8))
            grid->cells[8][2] = 25;
    } else {
        grid->cells[8][0] = 26;
        grid->cells[8][1] = -1;
        grid->cells[8][2] = -1;
        if (SceneInput_TestGridFlags(grid, 8))
            grid->cells[8][3] = -1;
        else
            grid->cells[8][3] = 25;
    }
}
