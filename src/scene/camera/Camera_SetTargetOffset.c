#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"

void Camera_SetTargetOffset(struct SceneCameraVector *offset)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera != NULL)
        *(struct SceneCameraVector *)&camera->offsetX = *offset;
}
