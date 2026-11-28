#include "objects/markers/saved_position_marker.h"
#include "scene/motion/scene_actor_terrain.h"
s32 SavedPositionMarker_InitializeFromScript(struct SavedPositionMarker *marker, u32 unused1,
                                             u32 unused2)
{
    struct ContactSwarmSprite *secondary;
    u8 *secondaryPriority;
    struct ContactPosition *secondaryPosition;
    u8 *primaryPriority;
    u16 *paletteBase;
    struct ContactSwarmSprite *primary;
    struct ContactSwarmGraphics *secondaryGraphics;
    struct ContactSwarmGraphics *graphics;
    struct ContactPosition *position;
    s32 i;

    if (Script_SeekToKeyword('t'))
        marker->variant = Script_GetValue();
    else
        marker->variant = 0;
    if (Script_SeekToKeyword('p')) {
        marker->position.x = Script_GetValue();
        marker->position.y = Script_GetValue();
        marker->position.z = Script_GetValue();
        position = &marker->position;
        marker->position.y =
            SceneActorTerrain_GetHeight(SceneActorTerrain_GetCellIndex(position), position);
    } else {
        marker->position.x = 0;
        marker->position.y = 0;
        marker->position.z = 0;
    }
    if (Script_SeekToKeyword('R'))
        marker->scriptId = Script_GetValue();
    else
        marker->scriptId = 0;
    if (Script_SeekToKeyword('A')) {
        paletteBase = &marker->paletteBase;
        graphics = &marker->primary.graphics;
        primary = &marker->primary.sprite;
        primaryPriority = &marker->primary.sprite.priority;
        secondaryGraphics = &marker->secondary.graphics;
        secondary = &marker->secondary.sprite;
        secondaryPriority = &marker->secondary.sprite.priority;
        secondaryPosition = &marker->secondary.sprite.position;
        for (i = 0; i < 2; i++)
            marker->scriptArgs[i] = Script_GetValue();
    } else {
        paletteBase = &marker->paletteBase;
        graphics = &marker->primary.graphics;
        primary = &marker->primary.sprite;
        primaryPriority = &marker->primary.sprite.priority;
        secondaryGraphics = &marker->secondary.graphics;
        secondary = &marker->secondary.sprite;
        secondaryPriority = &marker->secondary.sprite.priority;
        secondaryPosition = &marker->secondary.sprite.position;
        for (i = 0; i < 2; i++)
            marker->scriptArgs[i] = 0;
    }
    if (marker->variant == 0) {
        u32 tile = 0x166;
        *paletteBase = tile;
    } else {
        u32 tile = 0x167;
        *paletteBase = tile;
    }
    AnimData_Load(graphics, 0xA152);
    Sprite_Init(primary, graphics, 0);
    AnimData_SelectPaletteBank(graphics, *paletteBase);
    marker->primary.sprite.flags |= 0x200;
    *primaryPriority = 3;
    marker->primary.sprite.position = marker->position;
    AnimData_Load(secondaryGraphics, 0xA152);
    Sprite_Init(secondary, secondaryGraphics, 0);
    AnimData_SelectPaletteBank(secondaryGraphics, *paletteBase);
    marker->secondary.sprite.flags |= 0x400;
    *secondaryPriority = 3;
    *secondaryPosition = marker->position;
    SavedPositionMarker_SetState(marker, SavedPositionMarker_TickIdle);
    return 0;
}
