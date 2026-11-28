#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"

void sub_08225F40(void)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera != NULL)
        camera->secondaryMode = 0;
}
