#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"

void Camera_ClearInstance(void)
{
    gActiveCamera = NULL;
}
