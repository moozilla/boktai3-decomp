#include "minigames/coffin_bike/coffin_bike.h"
#include "global.h"
#include "engine/engine_pause.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "link/wireless/scene_pool.h"
void Anim_Remove(void *);
void Sound_StopSong(u32);
void SceneMessages_UnregisterReceiver(void *);
void SpatialIndex_RemoveEntry(void *);
s32 MotionActor_Destroy(struct CoffinBike *bike)
{
    struct CoffinBikeMotion *motion = &bike->motion;
    s32 i;

    for (i = 0; i < 5; i++)
        Anim_Remove(&bike->model.view.parts[i]);
    SpatialIndex_RemoveEntry(&motion->motionFlags);
    if (!Engine_PauseBits(0x800))
        SceneMessages_UnregisterReceiver(&bike->queue);
    Sound_StopSong(0x87);
    Sound_StopSong(0x88);
    Sound_StopSong(0x89);
    Sound_StopSong(0x8A);
    Sound_StopSong(0x8B);
    Sound_StopSong(0x93);
    gParticipantActors[bike->participant] = 0;
    return 0;
}
