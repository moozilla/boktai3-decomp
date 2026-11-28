#include "scene/actor/scene_actor_components.h"
#include "global.h"
#include "engine/video/render.h"

void Terrain_MoveFootprint(void *, void *, void *, u16, u16, u8);

void Obj_StepPosition(struct SceneActorBody *body)
{
    if (body->movementProbe != NULL) {
        switch (gCamera.mode) {
            case 0:
                Terrain_MoveFootprint(body->movementProbe, &body->position, &body->motion,
                                      body->probeExtentX, body->probeExtentZ, body->mode);
                break;
            case 1:
                body->position.x += body->motion.x;
                body->position.y += body->motion.z;
                body->position.z = 0;
                break;
        }
    } else {
        body->position.x += body->motion.x;
        body->position.y += body->motion.y;
        body->position.z += body->motion.z;
    }
    {
        u32 *q = body->sprite;
        if (q != 0) {
            u32 x = *(u32 *)&body->position.x;
            u32 y = *(u32 *)&body->position.z;
            q[7] = x;
            q[8] = y;
        }
    }
    {
        u32 *q = (u32 *)body->keyframeDisplay;
        if (q != 0) {
            u32 x = *(u32 *)&body->position.x;
            u32 y = *(u32 *)&body->position.z;
            q[8] = x;
            q[9] = y;
        }
    }
    body->motion.x = 0;
    body->motion.y = 0;
    body->motion.z = 0;
}
