#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "global.h"
#include "scene/actor/scene_actor_placement.h"
// sets motion flag 0x20 then replaces response slot 3 clears tracking flag 8 and status bit 0x1000000 and plays song 0x13E; unreferenced reaction handle
void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);
void Sound_PlaySong(u32);

static inline void SetFlags(struct RoomActor *actor, u16 mask)
{
    actor->motionFlags = mask | actor->motionFlags;
}
s32 SceneActorPlacement_PlaySoundAndReplaceResponse(struct RoomActor *actor)
{
    SetFlags(actor, 0x20);
    SceneActorAttachment_ReplaceResponseSlot(actor, 3, 0, actor->category);
    ActorStatus_ClearTrackingFlags(&actor->tracking, 8);
    SceneActorChase_AndWordFlags(&actor->statusFlags, ~ROOM_ACTOR_STATUS_INTERACTING);
    Sound_PlaySong(0x13e);
    return 1;
}
