#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"
#include "engine/video/render.h"
void Camera_TrackActor(u32, struct CameraPosition *);

void sub_082263DC(u32 id, struct CameraPosition *offset)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->completionMode = 0;
        Camera_TrackActor(id, offset);
    }
}
