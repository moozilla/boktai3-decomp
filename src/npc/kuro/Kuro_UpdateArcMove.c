#include "npc/manager/scene_actor_lifecycle.h"
#include "engine/math/math_shift.h"

extern s16 gSineTable[];
s32 Div(s32, s32);
void Kuro_PlayTaggedAnimation(struct SceneActor *, s32, s32, s32, s32);

void Kuro_UpdateArcMove(void *ctx, struct SceneActor *actor)
{
    struct KuroMoveWork *tag = &actor->work.kuro;
    struct ContactPosition *position = &actor->body.position;
    u32 next;
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        actor->targetAngle = 0;
        actor->body.direction = 0;
        actor->facing8 = 3;
        actor->facing4 = 1;
        Kuro_PlayTaggedAnimation(actor, 20, 1, 0, 4);
        tag->velocity = 20;
        position->x = tag->startX;
        position->y = tag->startY;
        position->z = tag->startZ;
    }
    SceneActor_SetFlags(actor, SCENE_ACTOR_FLAG_FREE_HEIGHT);
    switch (tag->phase) {
        case 0: {
            s32 dx, dz, height;
            struct KuroMoveWork *landing;
            tag->entered = 0;
            dx = actor->target.x - tag->startX;
            dz = actor->target.z - tag->startZ;
            position->x = tag->startX + Div(tag->ticks * dx, tag->duration);
            position->z = tag->startZ + Div(tag->ticks * dz, tag->duration);
            height = 200 * gSineTable[Div(tag->ticks << 7, tag->duration) & 255];
            landing = tag;
            position->y = tag->startY + Math_ShiftTowardZero(height, 12);
            if (tag->ticks >= tag->duration) {
                position->y = actor->target.y;
                next = 1;
                landing->phase = 1;
                landing->entered = next;
                landing->ticks = 0;
                actor->finished = 1;
            }
            break;
        }
        case 1:
            tag->entered = 0;
            break;
    }
}
