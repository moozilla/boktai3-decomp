#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"

void Camera_SnapTo(struct SceneCameraVector *);

void Camera_SnapToWithoutCompletion(struct SceneCameraVector *position)
{
    struct SceneCameraController *camera = (void *)gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_SnapTo(position);
    }
}
