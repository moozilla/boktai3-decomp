#include "scene/camera/scene_camera_vector_layout.h"
#include "global.h"
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void Camera_SetBounds(void *, void *);
void Camera_SetBoundsFromScript(void)
{
    struct SceneCameraVector low, high;
    if (Script_SeekToKeyword('I')) {
        low.x = Script_GetValue();
        low.y = Script_GetValue();
        low.z = Script_GetValue();
        if (Script_SeekToKeyword('A')) {
            high.x = Script_GetValue();
            high.y = Script_GetValue();
            high.z = Script_GetValue();
            Camera_SetBounds(&low, &high);
        }
    }
}
