#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"

void Camera_ApplyPositionBounds(struct SceneCameraController *, struct CameraPosition *);

/* Move the camera to position at once (clamped), and when it is not moving refresh the scroll
   position from it plus the current shake offset. */
void Camera_SetPosition(u16 *position)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera) {
        camera->target.x = position[0];
        camera->target.y = position[1];
        camera->target.z = position[2];
        Camera_ApplyPositionBounds(camera, &camera->target);
        camera = gActiveCamera;
        camera->secondaryMode = 1;
        if (camera->moving == 0) {
            gCamera.position.x = camera->target.x + camera->shakeOffsetX;
            gCamera.position.y = camera->target.y;
            gCamera.position.z = camera->target.z + camera->shakeOffsetZ;
            SceneCamera_Project((void *)&gCameraOrigin, &gCamera.position);
        }
    }
}
