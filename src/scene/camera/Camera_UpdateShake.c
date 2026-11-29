#include "scene/camera/scene_camera_controller.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"

s32 Div(s32, s32);
s32 DivArmMod(s32, s32);
void Camera_NotifyMoveComplete(struct SceneCameraController *);

u32 Camera_UpdateShake(struct SceneCameraController *camera)
{
    if (camera->field84) {
        if (camera->unknown8A) {
            camera->field86 =
                Div(camera->field86 * camera->unknown8A + camera->field88, camera->unknown8A + 1);
            camera->field7E = camera->field86;
            camera->unknown8A--;
            if (camera->unknown8A == 0) {
                if (camera->field85) {
                    camera->field84 = 0;
                    camera->field85 = 0;
                    camera->field86 = 0;
                    camera->field88 = 0;
                } else
                    camera->field86 = camera->field88;
                Camera_NotifyMoveComplete(camera);
            }
        } else
            camera->field7E = camera->field86;
    }
    if (camera->field7E) {
        camera->field80 =
            DivArmMod(camera->field7E, ParticleRandom_ReadDirectSample(gRandomTable)) -
            (camera->field7E >> 1);
        camera->field82 =
            DivArmMod(camera->field7E, ParticleRandom_ReadDirectSample(gRandomTable)) -
            (camera->field7E >> 1);
        gCamera.position.x += camera->field80;
        gCamera.position.z += camera->field82;
        camera->field7E = 0;
    } else {
        camera->field80 = 0;
        camera->field82 = 0;
    }
}
