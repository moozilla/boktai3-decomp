#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
// Clears completionMode then calls Camera_SetQuake
void Camera_SetQuake(s32, s32, s32);

void Camera_SetQuakeWithoutCompletion(s32 target, s32 frames, s32 mode)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_SetQuake(target, frames, mode);
    }
}
