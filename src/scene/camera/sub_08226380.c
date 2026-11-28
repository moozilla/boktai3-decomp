#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"

void Camera_PanTo(s32, void *);
void sub_08226380(s32 speed, void *target)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_PanTo(speed, target);
    }
}
