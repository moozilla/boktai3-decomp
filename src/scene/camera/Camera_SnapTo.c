#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"

/* Camera command 1 (snap_to): move the camera to pos at once and recompute
   the scroll origin (gCameraOrigin) from its isometric projection. */
void Camera_SnapTo(struct SceneCameraVector *pos)
{
    struct SceneCameraController *c = ((struct SceneCameraController *)gActiveCamera);
    if (c) {
        c->position.x = pos->x;
        c->position.y = pos->y;
        c->position.z = pos->z;
        gCamera.position.x = c->position.x;
        gCamera.position.y = c->position.y;
        gCamera.position.z = c->position.z;
        SceneCamera_Project((void *)&gCameraOrigin, &gCamera.position);
        ((struct SceneCameraController *)gActiveCamera)->moving = 1;
        ((struct SceneCameraController *)gActiveCamera)->positionMode = 1;
    }
}
