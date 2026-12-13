#include "global.h"
#include "monsters/centipede/centipede_body.h"

void Centipede_SelectWanderRoute(struct ChaseActor *);
void Centipede_UpdateOscillation(struct ChaseActor *, s32 limit, s32 scale);

/* Only the two absolute speeds survive in the game. A cardinal step is
 * one possible reconstruction of the discarded result. */
static inline struct ContactPosition Centipede_RetractionDirection(const struct ChaseActor *actor)
{
    s32 x = actor->base.secondaryMotion.x;
    s32 speedX = x < 0 ? -x : x;
    s32 z = actor->base.secondaryMotion.z;
    s32 speedZ = z < 0 ? -z : z;

    if (speedX > speedZ) {
        x = x < 0 ? -1 : 1;
        z = 0;
    } else if (z != 0) {
        x = 0;
        z = z < 0 ? -1 : 1;
    }
    return (struct ContactPosition){x, 0, z, 0};
}

void Centipede_UpdateRetraction(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, CentipedeBody_UpdateChargeSpread, 0x23);
        actor->base.bounceTenths = 8;
    }

    (void)Centipede_RetractionDirection(actor);
    Centipede_UpdateSegmentPositions(actor, 4, 0x6400);
    Centipede_UpdateOscillation(actor, 430, 40);

    if (actor->base.stepDone) {
        Centipede_SelectWanderRoute(actor);
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, 2);
    } else {
        actor->base.stateTimer++;
    }
}
