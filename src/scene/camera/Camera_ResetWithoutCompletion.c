#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
// Clears completionMode then calls Camera_Reset; same pattern as Camera_SnapToWithoutCompletion
void Camera_Reset(void);

void Camera_ResetWithoutCompletion(void)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_Reset();
    }
}
