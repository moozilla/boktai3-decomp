#include "scene/actor/scene_actors.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "bosses/count/count.h"

void RouteSpriteActor_Create(void *, void *, int, int, int, int, int, int, int, int, int, int);

static inline void add(struct ContactPosition *a, struct ContactPosition *b)
{
    a->x += b->x;
    a->y += b->y;
    a->z += b->z;
}

void SceneActors_UpdateRouteProjectileAttack(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    struct ContactPosition spawn;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        SceneActors_SetFacing(p, p->requestedAngle);
        if (count->formFlags & 1)
            sequence = 26;
        else
            sequence = 64;
        SceneActors_StartAnimation(p, &count->animation, (int)&count->animationResource, sequence,
                                   2, 4);
        Sound_PlaySongChecked(890);
    }
    if (!p->actionTryUpdate(p)) {
        if (!p->actionReset(p)) {
            if (tick == 16)
                Sound_PlaySongChecked(849);
            if ((tick & 31) == 16) {
                SceneActor_SetChargeOffset(p->bodyDirection, &spawn, 128);
                spawn.y = 256;
                add(&spawn, (struct ContactPosition *)&p->target);
                RouteSpriteActor_Create(&spawn, p->playerPositions[0], 6, 6,
                                        count->routeShotAmount,
                                        count->routeShotKind, 0, 20, 20, 0, 0, 3);
            }
            if (count->animation.status & 2)
                p->actionFinished = 1;
        }
    }
}
