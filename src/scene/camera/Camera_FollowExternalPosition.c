#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
// Points the camera at an external position and enable flag and selects position mode 7 without completion

void Camera_FollowExternalPosition(struct CameraPosition *source, u32 *enabled)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->source = source;
        camera->enabled = enabled;
        camera->moving = 1;
        camera->positionMode = 7;
        camera->completionMode = 0;
    }
}
