#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"
// Removes the current shake displacement from the camera position and reprojects then clears the shake strength (field7E set by Camera_RequestShake) and
void Camera_StopShake(void)
{
    if (gActiveCamera) {
        gCamera.position.x -= gActiveCamera->field80;
        gCamera.position.z -= gActiveCamera->field82;
        SceneCamera_Project((void *)&gCameraOrigin, &gCamera.position);
        gActiveCamera->field7E = 0;
        gActiveCamera->field80 = 0;
        gActiveCamera->field82 = 0;
    }
}
