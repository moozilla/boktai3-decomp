#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
// Clears completionMode then calls Camera_SetSway
void Camera_SetSway(s32, s32, s32);

void Camera_SetSwayWithoutCompletion(s32 target, s32 frames, s32 mode)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_SetSway(target, frames, mode);
    }
}
