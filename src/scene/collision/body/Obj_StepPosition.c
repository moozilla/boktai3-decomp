#include "scene/actor/scene_actor_components.h"
#include "global.h"
#include "engine/video/render.h"
#include "effects/projectiles/contact_swarm_sprite.h"

void Terrain_MoveFootprint(void *, void *, void *, u16, u16, u8);

/* The keyframe display's world position, at +0x20. */
struct SceneBodyDisplay {
    u8 unknown0[0x20];
    struct ContactPosition position;
};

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
    if (body->sprite != NULL)
        ((struct ContactSwarmSprite *)body->sprite)->position = body->position;
    if (body->keyframeDisplay != NULL)
        ((struct SceneBodyDisplay *)body->keyframeDisplay)->position = body->position;
    body->motion.x = 0;
    body->motion.y = 0;
    body->motion.z = 0;
}
