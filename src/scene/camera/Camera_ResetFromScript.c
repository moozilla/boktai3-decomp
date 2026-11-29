#include "global.h"
#include "engine/ram.h"
void Camera_ReadMoveRate(struct SceneCameraController *);
void Camera_Reset(void);
void Camera_ResetFromScript(void)
{
    Camera_ReadMoveRate(gActiveCamera);
    Camera_Reset();
}
