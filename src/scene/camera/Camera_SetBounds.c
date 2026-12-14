#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"

void Camera_ApplyPositionBounds(struct SceneCameraController *, struct CameraPosition *);
/* Camera mode 2 with limits from two ranges {start, ?, end} (+0x8E..+0x94),
   then Camera_ApplyPositionBounds (tentative). */
void Camera_SetBounds(struct SceneCameraVector *low, struct SceneCameraVector *high)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera) {
        camera->minBounds[0] = low->z - low->x;
        camera->minBounds[1] = low->z + low->x - low->y;
        camera->maxBounds[0] = high->z - high->x;
        camera->maxBounds[1] = high->z + high->x - high->y;
        camera->boundsMode = 2;
        Camera_ApplyPositionBounds(camera, &gCamera.position);
    }
}
