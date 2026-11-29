#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"
void sub_082260D8(void)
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
