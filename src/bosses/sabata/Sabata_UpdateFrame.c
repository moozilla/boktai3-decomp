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
void Sabata_UpdateFrame(struct Sabata *sabata)
{
    struct Sabata *owner = sabata;
    struct SceneActorBody *body = &sabata->base.body;
    s32 i;
    Sabata_DispatchCommands(sabata);
    if (SceneActorState_TestFlags((struct StateActor *)sabata, 0x80000))
        sabata->base.body.movementProbe = 0;
    else if (!sabata->base.body.movementProbe) {
        CellObject_Init(sabata->cellObject, &sabata->base.body.position);
        sabata->base.body.movementProbe = sabata->cellObject;
    }
    Obj_StepPosition(body);
    NavMesh_UpdateProbe(&sabata->route, &body->position);
    SceneActors_UpdateAnimation(owner, &sabata->graphics, &sabata->animationResource);
    sabata->graphics.position.x = body->position.x;
    sabata->graphics.position.y = body->position.y;
    sabata->graphics.position.z = body->position.z;
    if (SceneActorState_TestFlags((struct StateActor *)owner, 0x20000)) {
        sabata->graphics.position.x += SceneActor_ChargeComponent(
            gSineTable[(sabata->shakeAngle + 64) & 255] * (sabata->shakeStrength << 2));
        sabata->graphics.position.z +=
            SceneActor_ChargeComponent(gSineTable[sabata->shakeAngle] * (sabata->shakeStrength << 2));
    }
    if (sabata->trembleFrames) {
        u32 angle;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        angle = *(u16 *)(RANDOM_TABLE_ADDR + (gRandomIndex << 1));
        sabata->graphics.position.x +=
            SceneActor_ChargeComponent(gSineTable[(angle + 64) & 255] * (sabata->trembleFrames << 2));
        sabata->graphics.position.z +=
            SceneActor_ChargeComponent(gSineTable[angle & 255] * (sabata->trembleFrames << 2));
        sabata->trembleFrames--;
    }
    if (sabata->framesSinceHit <= 89)
        sabata->framesSinceHit++;
    else
        sabata->recentHitCount = 0;
    if (sabata->quickTurnTimer == 0)
        sabata->quickTurn = 0;
    else {
        sabata->quickTurnTimer--;
        sabata->quickTurn = 1;
    }
    SceneActors_UpdateTargetMetrics(owner);
    for (i = 0; i < sabata->playerCount; i++) {
        struct SceneActorBody *self = &owner->base.body;

        if (owner->base.playerPositions[i]) {
            s32 x = owner->base.playerPositions[i]->x - self->position.x;
            s32 z = owner->base.playerPositions[i]->z - self->position.z;

            owner->base.playerBearings[i] = Math_Atan2(x, z);
            owner->base.playerDistances[i] = x * x + z * z;
        }
    }
}
