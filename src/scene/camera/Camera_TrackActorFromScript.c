#include "engine/video/render.h"
#include "global.h"
#include "engine/ram.h"
// Reads the actor (n) and optional offset (o) from script and the move rate then calls Camera_TrackActor
u32 Script_SeekToKeyword(u32);
s32 Script_GetValue(void);
void Camera_ReadMoveRate(struct SceneCameraController *);
void Camera_TrackActor(s32, struct CameraPosition *);
void Camera_TrackActorFromScript(void)
{
    s32 actor;
    struct CameraPosition offset;
    if (!Script_SeekToKeyword('n'))
        return;
    actor = Script_GetValue();
    if (Script_SeekToKeyword('o')) {
        offset.x = Script_GetValue();
        offset.y = Script_GetValue();
        offset.z = Script_GetValue();
    } else {
        offset.x = 0;
        offset.y = 0;
        offset.z = 0;
    }
    Camera_ReadMoveRate(gActiveCamera);
    Camera_TrackActor(actor, &offset);
}
