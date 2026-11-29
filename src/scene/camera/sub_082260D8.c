#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/video/render.h"
#include "engine/ram.h"
struct Vec {
    s16 x, y, z;
};
static inline int scale(int input)
{
    int v = input * 3;
    return v >= 0 ? v >> 5 : -(-v >> 5);
}
static inline void project(struct Vec *out, struct CameraPosition *in)
{
    s32 x;
    s32 z, h, y;
    x = in->x;
    z = in->z;
    out->x = scale(x - z);
    h = scale(x + z);
    y = scale(in->y);
    out->y = h - y;
    out->z = h + y;
}
void sub_082260D8(void)
{
    if (gActiveCamera) {
        gCamera.position.x -= ((struct SceneCameraController *)gActiveCamera)->field80;
        gCamera.position.z -= ((struct SceneCameraController *)gActiveCamera)->field82;
        project(&gCameraOrigin, &gCamera.position);
        ((struct SceneCameraController *)gActiveCamera)->field7E = 0;
        ((struct SceneCameraController *)gActiveCamera)->field80 = 0;
        ((struct SceneCameraController *)gActiveCamera)->field82 = 0;
    }
}
