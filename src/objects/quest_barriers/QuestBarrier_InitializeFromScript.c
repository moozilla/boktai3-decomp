#include "objects/quest_barriers/quest_barrier.h"
#include "scene/motion/scene_actor_terrain.h"
s32 QuestBarrier_InitializeFromScript(struct BreakableProp *prop, u32 id, u32 unused)
{
    struct ContactPackedVector packet;
    struct ContactPosition *position;
    u32 height;
    if (Script_SeekToKeyword('p')) {
        packet.x = ((Script_GetValue() >> 8) << 8) + 128;
        packet.y = Script_GetValue();
        packet.z = ((Script_GetValue() >> 8) << 8) + 128;
    } else {
        packet.x = 0;
        packet.y = 0;
        packet.z = 0;
    }
    position = (void *)&packet;
    height = SceneActorTerrain_GetHeight(SceneActorTerrain_GetCellIndex(position), position);
    packet.y = height;
    prop->cell = SceneActorTerrain_GetCellIndex((void *)&packet);
    prop->height = (packet.y >> 8) + 1;
    TerrainModifiers_RegisterCell(prop->terrainRegistration, prop->cell, 0, prop->height, 255,
                                  0x103);
    QuestBarrier_InitializeSprite(prop, &packet);
    QuestBarrier_InitializeCollider(prop, id, &packet);
    if (Script_SeekToKeyword('R'))
        prop->scriptId = Script_GetValue();
    else
        prop->scriptId = 0;
    return 0;
}
