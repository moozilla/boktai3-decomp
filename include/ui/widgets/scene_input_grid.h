#ifndef GUARD_SCENE_INPUT_GRID_H
#define GUARD_SCENE_INPUT_GRID_H
#include "ui/widgets/scene_input.h"
#include "ui/widgets/scene_input_navigation.h"
void SceneInput_BeginPairTransition(struct SceneInputPair *, const u32 *,
                                    const struct ContactPosition *, const struct ContactPosition *,
                                    const u32 *, const u32 *, u32);
s32 SceneInput_TickPairTransition(struct SceneInputPair *);
s8 SceneInput_GetGridSelection(struct SceneInputGrid *);
void SceneInput_RebuildGrid(struct SceneInputGrid *);
void SceneInput_SetGridFlags(struct SceneInputGrid *, u32);
u32 SceneInput_TestGridFlags(struct SceneInputGrid *, u32);
#endif
