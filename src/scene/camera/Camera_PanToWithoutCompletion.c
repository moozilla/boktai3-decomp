#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
// Clears completionMode then calls Camera_PanTo; used by the pile driver scenes

void Camera_PanTo(s32, void *);
void Camera_PanToWithoutCompletion(s32 speed, void *target)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_PanTo(speed, target);
    }
}
