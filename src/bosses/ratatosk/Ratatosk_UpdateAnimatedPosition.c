#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
s32 Math_Atan2(s32, s32);
s32 Mod(s32, s32);
void Ratatosk_OscillateScale(struct Ratatosk *);
s32 SceneActors_UpdateAnimation(void *, void *, s32);
void Obj_StepPosition(void *);
void Ratatosk_UpdateOrbPointDistancesToSelf(struct Ratatosk *);
void Ratatosk_UpdatePointDistancesToPlayer(struct Ratatosk *);
void Ratatosk_UpdateSunOrbDistancesToSelf(struct Ratatosk *);
void Ratatosk_UpdateSunOrbDistancesToPlayer(struct Ratatosk *);
void Ratatosk_DispatchSceneCommands(struct Ratatosk *);
void Ratatosk_UpdateSunOrbPlayerTransfer(struct Ratatosk *);
void Ratatosk_UpdateAnimatedPosition(struct Ratatosk *p)
{
    struct Ratatosk *actor = p;
    struct SceneActorBody *body = &p->base.body;
    p->base.actionAnimation = RATATOSK_MOVE_NONE;
    Ratatosk_DispatchSceneCommands(p);
    Obj_StepPosition(body);
    if (Mod(p->base.callbackFrame, 30) == 0) {
        Ratatosk_UpdateOrbPointDistancesToSelf(p);
        Ratatosk_UpdateSunOrbDistancesToSelf(p);
    }
    if (Mod(p->base.callbackFrame, 30) == 15) {
        Ratatosk_UpdatePointDistancesToPlayer(p);
        Ratatosk_UpdateSunOrbDistancesToPlayer(p);
    }
    Ratatosk_UpdateSunOrbPlayerTransfer(actor);
    SceneActors_UpdateAnimation(actor, &actor->animation, (s32)&actor->animationResource);
    Ratatosk_OscillateScale(actor);
    actor->animation.position.x = body->position.x;
    actor->animation.position.y = body->position.y + (actor->distance >> 4);
    actor->animation.position.z = body->position.z;
    if (actor->base.playerPositions[0]) {
        s32 dx = actor->base.playerPositions[0]->x - body->position.x;
        s32 dz = actor->base.playerPositions[0]->z - body->position.z;
        actor->base.playerBearings[0] = Math_Atan2(dx, dz);
        actor->base.playerDistances[0] = dx * dx + dz * dz;
    }
}
