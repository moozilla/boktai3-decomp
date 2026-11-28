#include "objects/markers/interaction_marker.h"
#include "scene/terrain/terrain_collision.h"
u8 *TerrainModifiers_FindCellOverride(s32, s32);
void SceneBody_Init(void *, u32, void *, u32, u32, void *);
void TerrainOverlay_QueueAddActor(void *);
s32 InteractionMarker_InitializeFromScript(struct InteractionMarker *marker, u32 id, u32 unused)
{
    struct ContactPosition *primaryPosition;
    struct ContactPosition *position;
    u8 *secondaryPriority;
    struct ContactPosition *secondaryPosition;
    struct ContactSwarmSprite *primary;
    struct ContactSwarmGraphics *secondaryGraphics;
    u8 *primaryPriority;
    struct ContactSwarmGraphics *graphics;
    struct ContactSwarmSprite *secondary;
    s32 i;
    marker->id = id;
    if (Script_SeekToKeyword('p')) {
        u32 cell, height, surface;
        struct TerrainCell *properties;
        struct TerrainCellOverride *override;
        struct ContactPosition *point;
        s32 x, z;
        marker->position.x = Script_GetValue();
        marker->position.y = Script_GetValue();
        marker->position.z = Script_GetValue();
        point = &marker->position;
        x = point->x >> 8;
        z = point->z >> 8;
        position = point;
        if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
            cell = 0;
        else
            cell = gTerrainMap->rows[z] + x;
        override = (struct TerrainCellOverride *)TerrainModifiers_FindCellOverride(cell, 1);
        if (override)
            properties = &override->cell;
        else
            properties = &((struct TerrainGrid *)gTerrainMap->cells)->cells[cell];
        surface = properties->shapeAndHeight >> 4;
        height = (properties->shapeAndHeight & 15) << 8;
        switch (surface) {
            case 1:
                height -= (u8)point->z;
                break;
            case 2:
                height -= (u8)point->x;
                break;
        }
        marker->position.y = height;
    } else {
        marker->position.x = 0;
        marker->position.y = 0;
        marker->position.z = 0;
        position = &marker->position;
    }
    if (Script_SeekToKeyword('s'))
        marker->scriptId = Script_GetValue();
    else
        marker->scriptId = 0;
    if (Script_SeekToKeyword('A')) {
        graphics = &marker->primary.graphics;
        primary = &marker->primary.sprite;
        primaryPriority = &marker->primary.sprite.priority;
        primaryPosition = &marker->primary.sprite.position;
        secondaryGraphics = &marker->secondary.graphics;
        secondary = &marker->secondary.sprite;
        secondaryPriority = &marker->secondary.sprite.priority;
        secondaryPosition = &marker->secondary.sprite.position;
        for (i = 0; i < 2; i++)
            marker->scriptArgs[i] = Script_GetValue();
    } else {
        graphics = &marker->primary.graphics;
        primary = &marker->primary.sprite;
        primaryPriority = &marker->primary.sprite.priority;
        primaryPosition = &marker->primary.sprite.position;
        secondaryGraphics = &marker->secondary.graphics;
        secondary = &marker->secondary.sprite;
        secondaryPriority = &marker->secondary.sprite.priority;
        secondaryPosition = &marker->secondary.sprite.position;

        for (i = 0; i < 2; i++)
            marker->scriptArgs[i] = 0;
    }
    if (Script_SeekToKeyword('h'))
        marker->bodyEnabled = Script_GetValue();
    else
        marker->bodyEnabled = 0;
    if (marker->bodyEnabled) {
        SceneBody_Init(marker->body, marker->id, position, 0, 7, marker);
        TerrainOverlay_QueueAddActor(marker->body);
    }
    marker->paletteBase = 0xA9;
    AnimData_Load(graphics, 0xBA8);
    Sprite_Init(primary, graphics, 0);
    primary->frame = 7;
    AnimData_SelectPaletteBank(graphics, marker->paletteBase);
    marker->primary.sprite.flags |= 0x200;
    *primaryPriority = 3;
    *primaryPosition = *position;
    AnimData_Load(secondaryGraphics, 0xBA8);
    Sprite_Init(secondary, secondaryGraphics, 0);
    secondary->frame = 7;
    AnimData_SelectPaletteBank(secondaryGraphics, marker->paletteBase);
    secondary->flags |= 0x400;
    *secondaryPriority = 3;
    *secondaryPosition = *position;
    InteractionMarker_SetState(marker, InteractionMarker_TickIdle);
    return 0;
}