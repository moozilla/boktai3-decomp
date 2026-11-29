#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "engine/video/render.h"

void Camera_SetTargetOffset(struct CameraPosition *offset)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL)
        camera->offset = *offset;
}
