#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
s32 Math_Atan2(s32, s32);
s32 Mod(s32, s32);
void Ratatosk_OscillateScale(struct Ratatosk *);
s32 SceneActors_UpdateAnimation(void *, void *, s32);
void Obj_StepPosition(void *);
void ActorProximity_UpdateSquaredDistances(struct Ratatosk *);
void Ratatosk_UpdatePointDistancesToPlayer(struct Ratatosk *);
void SceneDistance_UpdateLinkedDistances(struct Ratatosk *);
void SceneDistance_UpdateLinkedTargetDistances(struct Ratatosk *);
void Ratatosk_DispatchSceneCommands(struct Ratatosk *);
void Ratatosk_UpdateSunOrbPlayerTransfer(struct Ratatosk *);
void Ratatosk_UpdateAnimatedPosition(struct Ratatosk *p)
{
    struct Ratatosk *actor = p;
    struct SceneActorBody *body = &p->body;
    p->actionAnimation = RATATOSK_MOVE_NONE;
    Ratatosk_DispatchSceneCommands(p);
    Obj_StepPosition(body);
    if (Mod(p->callbackFrame, 30) == 0) {
        ActorProximity_UpdateSquaredDistances(p);
        SceneDistance_UpdateLinkedDistances(p);
    }
    if (Mod(p->callbackFrame, 30) == 15) {
        Ratatosk_UpdatePointDistancesToPlayer(p);
        SceneDistance_UpdateLinkedTargetDistances(p);
    }
    Ratatosk_UpdateSunOrbPlayerTransfer(actor);
    SceneActors_UpdateAnimation(actor, &actor->animation, (s32)&actor->animationResource);
    Ratatosk_OscillateScale(actor);
    actor->animation.position.x = body->position.x;
    actor->animation.position.y = body->position.y + (actor->distance >> 4);
    actor->animation.position.z = body->position.z;
    if (actor->playerPosition) {
        s32 dx = actor->playerPosition->x - body->position.x;
        s32 dz = actor->playerPosition->z - body->position.z;
        actor->requestedAngle = Math_Atan2(dx, dz);
        actor->playerDistance = dx * dx + dz * dz;
    }
}
