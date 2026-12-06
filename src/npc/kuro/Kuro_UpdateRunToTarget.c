#include "global.h"
#include "engine/engine.h"
#include "engine/math/math_shift.h"
#include "scene/motion/scene_facing.h"
#include "npc/manager/scene_actor_lifecycle.h"
// Same as the walk handler but speed 8 and tagged animation 3

extern const s16 gUnk_086149C4[];

int Math_Atan2(int, int);
void Kuro_PlayTaggedAnimation(struct SceneActor *, int, int, int, int);

// confidence=low: advances toward the scripted position using the current movement angle
// (animation 3; Kuro_UpdateWalkToTarget is the same walk with animation 1 at speed 5).
void Kuro_UpdateRunToTarget(void *unused, struct SceneActor *actor)
{
    struct ContactPosition *pos;
    struct ContactPosition *target;
    int dx;
    int dz;
    int distance;
    struct ContactPosition *from;
    struct ContactPosition *to;
    int value;
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        Kuro_PlayTaggedAnimation(actor, 3, 1, 0, 4);
    }
    pos = &actor->body.position;
    target = &actor->target;
    dx = target->x - pos->x;
    dz = target->z - pos->z;
    distance = dx * dx + dz * dz;
    from = pos;
    to = target;
    if (distance <= 100) {
        actor->body.position = actor->target;
        actor->finished = 1;
    } else {
        u8 *facing = &actor->body.direction;
        struct ContactPosition *velocity = &actor->body.motion;
        int angle = *facing;
        int speed = 8;
        s32 product = speed * gUnk_086149C4[(angle + 64) & 255];
        u8 *savedFacing = facing;
        velocity->x = Math_ShiftTowardZero(product, 12);
        velocity->y = 0;
        velocity->z = Math_ShiftTowardZero(speed * gUnk_086149C4[angle], 12);
        actor->direction = Math_Atan2(to->x - from->x, to->z - from->z);
        value = actor->direction;
        *savedFacing = value;
        actor->facing8 = SceneFacing_EightWay(value);
        actor->facing4 = SceneFacing_FourWay(value);
        Kuro_PlayTaggedAnimation(actor, 3, 1, 0, 5);
    }
}
