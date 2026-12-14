#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "bosses/state_actor_action_entry.h"
#include "bosses/sabata/sabata.h"
#include "scene/motion/scene_actor_charge_offset.h"
extern s16 gSineTable[];
void Sabata_DispatchCommands(void *);
void CellObject_Init(void *, void *);
void Obj_StepPosition(void *);
void NavMesh_UpdateProbe(void *, void *);
void SceneActors_UpdateAnimation(void *, void *, void *);
void SceneActors_UpdateTargetMetrics(void *);
s32 Math_Atan2(s32, s32);

/* First of Sabata's per-frame updates: scene commands, movement, animation, the sprite's position
 * (with the hit shake and the tremble), the hit and quick-turn timers, and the bearing and
 * distance to each player. */
void Sabata_UpdateFrame(struct Sabata *p)
{
    struct Sabata *owner = p;
    struct SceneActorBody *body = &p->base.body;
    s32 i;
    Sabata_DispatchCommands(p);
    if (SceneActorState_TestFlags((struct StateActor *)p, 0x80000))
        p->base.body.movementProbe = 0;
    else if (!p->base.body.movementProbe) {
        CellObject_Init(p->cellObject, &p->base.body.position);
        p->base.body.movementProbe = p->cellObject;
    }
    Obj_StepPosition(body);
    NavMesh_UpdateProbe(&p->route, &body->position);
    SceneActors_UpdateAnimation(owner, &p->graphics, &p->animationResource);
    p->graphics.position.x = body->position.x;
    p->graphics.position.y = body->position.y;
    p->graphics.position.z = body->position.z;
    if (SceneActorState_TestFlags((struct StateActor *)owner, 0x20000)) {
        p->graphics.position.x += SceneActor_ChargeComponent(
            gSineTable[(p->shakeAngle + 64) & 255] * (p->shakeStrength << 2));
        p->graphics.position.z +=
            SceneActor_ChargeComponent(gSineTable[p->shakeAngle] * (p->shakeStrength << 2));
    }
    if (p->trembleFrames) {
        u32 angle;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        angle = *(u16 *)(RANDOM_TABLE_ADDR + (gRandomIndex << 1));
        p->graphics.position.x +=
            SceneActor_ChargeComponent(gSineTable[(angle + 64) & 255] * (p->trembleFrames << 2));
        p->graphics.position.z +=
            SceneActor_ChargeComponent(gSineTable[angle & 255] * (p->trembleFrames << 2));
        p->trembleFrames--;
    }
    if (p->framesSinceHit <= 89)
        p->framesSinceHit++;
    else
        p->recentHitCount = 0;
    if (p->quickTurnTimer == 0)
        p->quickTurn = 0;
    else {
        p->quickTurnTimer--;
        p->quickTurn = 1;
    }
    SceneActors_UpdateTargetMetrics(owner);
    for (i = 0; i < p->playerCount; i++) {
        struct SceneActorBody *self = &owner->base.body;

        if (owner->base.playerPositions[i]) {
            s32 x = owner->base.playerPositions[i]->x - self->position.x;
            s32 z = owner->base.playerPositions[i]->z - self->position.z;

            owner->base.playerBearings[i] = Math_Atan2(x, z);
            owner->base.playerDistances[i] = x * x + z * z;
        }
    }
}
