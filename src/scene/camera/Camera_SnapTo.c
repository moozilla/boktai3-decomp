#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"

/* Camera command 1 (snap_to): move the camera to pos at once and recompute
   the scroll origin (gCameraOrigin) from its isometric projection. */
void Camera_SnapTo(struct SceneCameraVector *position)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera) {
        camera->position.x = position->x;
        camera->position.y = position->y;
        camera->position.z = position->z;
        gCamera.position.x = camera->position.x;
        gCamera.position.y = camera->position.y;
        gCamera.position.z = camera->position.z;
        SceneCamera_Project((void *)&gCameraOrigin, &gCamera.position);
        gActiveCamera->moving = 1;
        gActiveCamera->positionMode = 1;
    }
}
