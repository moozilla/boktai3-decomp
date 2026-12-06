#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
// Clears completionMode then calls Camera_ReturnToDefault
void Camera_ReturnToDefault(s32);

void Camera_ReturnToDefaultWithoutCompletion(s32 duration)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_ReturnToDefault(duration);
    }
}
