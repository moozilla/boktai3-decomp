#include "scene/camera/scene_camera_vector_layout.h"
#include "global.h"
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void Camera_SetCenteredBounds(void *, void *);
void Camera_SetCenteredBoundsFromScript(void)
{
    struct SceneCameraVector a, b;
    if (Script_SeekToKeyword(0x49)) {
        a.x = Script_GetValue();
        a.y = Script_GetValue();
        a.z = Script_GetValue();
        if (Script_SeekToKeyword(0x41)) {
            b.x = Script_GetValue();
            b.y = Script_GetValue();
            b.z = Script_GetValue();
            Camera_SetCenteredBounds(&a, &b);
        }
    }
}
