#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/ram.h"

struct Rect {
    s16 x, size, y;
};
void Camera_ApplyPositionBounds(struct SceneCameraController *, struct CameraPosition *);
/* Camera mode 1 with limits centered on two ranges {center, size, center2}:
   center - size / 2 (+0x8E..+0x94), then Camera_ApplyPositionBounds (tentative). */
void Camera_SetCenteredBounds(struct Rect *low, struct Rect *high)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera) {
        camera->minBounds[0] = low->x - (low->size >> 1);
        camera->minBounds[1] = low->y - (low->size >> 1);
        camera->maxBounds[0] = high->x - (high->size >> 1);
        camera->maxBounds[1] = high->y - (high->size >> 1);
        camera->boundsMode = 1;
        Camera_ApplyPositionBounds(camera, &gCamera.position);
    }
}
