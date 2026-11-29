#include "scene/camera/scene_camera_vector_layout.h"
#include "global.h"
#include "engine/ram.h"
u32 Script_SeekToKeyword(u32);
s32 Script_GetValue(void);
void Camera_ReadMoveRate(struct SceneCameraController *);
void Camera_SnapTo(struct SceneCameraVector *);
void Camera_SnapToFromScript(void)
{
    struct SceneCameraVector pos;
    if (Script_SeekToKeyword('p')) {
        pos.x = Script_GetValue();
        pos.y = Script_GetValue();
        pos.z = Script_GetValue();
        Camera_ReadMoveRate(gActiveCamera);
        Camera_SnapTo(&pos);
    }
}
