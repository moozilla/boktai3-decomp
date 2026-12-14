#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

static inline void ContactPosition_Add(struct ContactPosition *dst,
                                       const struct ContactPosition *src)
{
    dst->x += src->x;
    dst->y += src->y;
    dst->z += src->z;
}

void CountMove_SwarmAttack(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    struct ContactPosition spawn;

    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 30;
        else
            sequence = 68;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 1, 4);
        Sound_PlaySongChecked(860);
    }
    if (p->actionTryUpdate(p))
        return;
    if (p->actionReset(p))
        return;
    if (tick > 10 && (tick & 7) == 7) {
        int direction;
        u32 random;
        if (p->animationFacing4 == 0 || p->animationFacing4 == 3)
            SceneActor_SetChargeOffset(p->animationFacing4 * 64 - 64, &spawn, 180);
        else
            SceneActor_SetChargeOffset(p->animationFacing4 * 64 - 64, &spawn, 110);
        ContactPosition_Add(&spawn, &body->position);
        spawn.y += 300;
        direction = count->swarmDirection;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        random = ((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
        direction -= 8;
        direction += random & 15;
        CountBats_SpawnCharge(count->bats, &spawn, direction, 20, 0, 0, 0);
        Sound_PlaySongChecked(234);
    }
    if (count->animation.status & 2) {
        if (tick > 40)
            p->actionFinished = 1;
    }
}
