#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_vector_layout.h"
void sub_082260D8(void)
{
    if (gActiveCamera) {
        gCamera.position.x -= ((struct SceneCameraController *)gActiveCamera)->field80;
        gCamera.position.z -= ((struct SceneCameraController *)gActiveCamera)->field82;
        SceneCamera_Project((void *)&gCameraOrigin, &gCamera.position);
        ((struct SceneCameraController *)gActiveCamera)->field7E = 0;
        ((struct SceneCameraController *)gActiveCamera)->field80 = 0;
        ((struct SceneCameraController *)gActiveCamera)->field82 = 0;
    }
}
