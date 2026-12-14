#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"
// Removes the current shake displacement from the camera position and reprojects then clears the shake strength (shakeStrength set by Camera_RequestShake) and
void Camera_StopShake(void)
{
    if (gActiveCamera) {
        gCamera.position.x -= gActiveCamera->shakeOffsetX;
        gCamera.position.z -= gActiveCamera->shakeOffsetZ;
        SceneCamera_Project((void *)&gCameraOrigin, &gCamera.position);
        gActiveCamera->shakeStrength = 0;
        gActiveCamera->shakeOffsetX = 0;
        gActiveCamera->shakeOffsetZ = 0;
    }
}
