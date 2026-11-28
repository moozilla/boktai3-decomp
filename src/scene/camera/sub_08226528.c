#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"

void sub_08226528(struct CameraPosition *source, u32 *enabled)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera != NULL) {
        camera->source = source;
        camera->enabled = enabled;
        camera->moving = 1;
        camera->positionMode = 7;
        camera->completionMode = 0;
    }
}
