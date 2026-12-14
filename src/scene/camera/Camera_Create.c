#include "global.h"
#include "engine/ram.h"

void *Task_Create(u32, u32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
s32 Camera_Initialize(void *, void *);
void Task_Kill(void *);
void Camera_Update(void);
void Camera_Destroy(void);

void *Camera_Create(void *id)
{
    void *camera;
    if (gActiveCamera != 0)
        return gActiveCamera;
    camera = Task_Create(7, 0xA4);
    if (camera != 0) {
        Task_SetCallbacks(camera, Camera_Update, Camera_Destroy);
        if (Camera_Initialize(camera, id) < 0) {
            Task_Kill(camera);
            return 0;
        }
    }
    return camera;
}
