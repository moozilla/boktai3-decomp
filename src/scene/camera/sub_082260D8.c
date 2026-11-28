#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/video/render.h"
#include "engine/ram.h"
struct Vec {
    s16 x, y, z;
};
static inline s32 scale(s32 input)
{
    s32 value = input * 3;
    if (value >= 0)
        value >>= 5;
    else
        value = -((-value) >> 5);
    return value;
}
static inline s32 scaleHeight(s32 input)
{
    s32 value = input * 3;
    if (value >= 0)
        return value >> 5;
    return -((-value) >> 5);
}
static inline void project(struct Vec *out, struct CameraPosition *in)
{
    s32 x;
    s32 z, h, y;
    x = in->x;
    z = in->z;
    out->x = scale(x - z);
    {
        s32 sum = x + z;
        h = scale(sum);
    }
    y = scaleHeight(in->y);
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
