#include "bosses/vanargand/scene_departure_display.h"

void Sound_StopSong(u32);
void SceneLink_RemoveNode(void *);
void SpatialIndex_RemoveEntry(void *);
void SceneActors_Destroy(void *);
void VanargandHead_RemoveSprites(struct DepartureActor *);

s32 VanargandHead_OnDestroy(struct DepartureActor *actor)
{
    Sound_StopSong(0x590);
    SceneLink_RemoveNode(actor->targetEntry);
    SpatialIndex_RemoveEntry(&actor->primaryFlags);
    SceneActors_Destroy(actor);
    VanargandHead_RemoveSprites(actor);
    return 0;
}
