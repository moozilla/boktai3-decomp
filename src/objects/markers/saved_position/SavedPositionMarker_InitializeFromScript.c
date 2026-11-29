#include "objects/markers/saved_position_marker.h"
#include "scene/motion/scene_actor_terrain.h"
s32 SavedPositionMarker_InitializeFromScript(struct SavedPositionMarker *marker, u32 unused1,
                                             u32 unused2)
{
    s32 i;
    struct ContactPosition *position;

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
        for (i = 0; i < 2; i++)
            marker->scriptArgs[i] = Script_GetValue();
    } else {
        for (i = 0; i < 2; i++)
            marker->scriptArgs[i] = 0;
    }
    if (marker->variant == 0)
        marker->paletteBase = 0x166;
    else
        marker->paletteBase = 0x167;
    AnimData_Load(&marker->primary.graphics, 0xA152);
    Sprite_Init(&marker->primary.sprite, &marker->primary.graphics, 0);
    AnimData_SelectPaletteBank(&marker->primary.graphics, marker->paletteBase);
    marker->primary.sprite.flags |= 0x200;
    marker->primary.sprite.priority = 3;
    marker->primary.sprite.position = marker->position;
    AnimData_Load(&marker->secondary.graphics, 0xA152);
    Sprite_Init(&marker->secondary.sprite, &marker->secondary.graphics, 0);
    AnimData_SelectPaletteBank(&marker->secondary.graphics, marker->paletteBase);
    marker->secondary.sprite.flags |= 0x400;
    marker->secondary.sprite.priority = 3;
    marker->secondary.sprite.position = marker->position;
    SavedPositionMarker_SetState(marker, SavedPositionMarker_TickIdle);
    return 0;
}
