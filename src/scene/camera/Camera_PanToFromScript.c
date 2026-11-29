#include "scene/camera/scene_camera_vector_layout.h"
#include "global.h"
#include "engine/ram.h"
u32 Script_SeekToKeyword(u32);
s32 Script_GetValue(void);
void Camera_ReadMoveRate(struct SceneCameraController *);
void Camera_PanTo(s32, struct SceneCameraVector *);
void Camera_PanToFromScript(void)
{
    struct SceneCameraVector pos;
    if (Script_SeekToKeyword('f')) {
        s32 value = Script_GetValue();
        if (Script_SeekToKeyword('p')) {
            pos.x = Script_GetValue();
            pos.y = Script_GetValue();
            pos.z = Script_GetValue();
            Camera_ReadMoveRate(gActiveCamera);
            Camera_PanTo(value, &pos);
        }
    }
}
