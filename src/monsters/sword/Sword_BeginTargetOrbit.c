#include "global.h"
#include "monsters/sword/sword_orbit.h"
#include "monsters/sword/sword_task.h"
#include "player/player.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"

// confidence=low: computes a target-relative endpoint before accelerating the turn.
extern s16 gSineTable[];
s32 Math_Atan2(s32, s32);
s32 Div(s32, s32);
void ActorPhase_AccelerateTurn(struct SwordComponent *);

void Sword_BeginTargetOrbit(struct SwordComponent *component)
{
    struct SwordTask *parent = component->motion.parent;
    s32 angle;
    s32 choice;
    s32 rotation;

    angle = Math_Atan2(parent->target->body.position.x - component->sprite.position.x,
                       parent->target->body.position.z - component->sprite.position.z);
    component->motion.angle = angle;
    rotation = 0xa0 - angle;
    component->motion.targetAngle = rotation;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    choice = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
    component->motion.orbitDirection = Sword_OrbitDirection(choice & 1);
    component->motion.turnSteps = 1;

    component->motion.origin.x = component->sprite.position.x;
    component->motion.origin.y = component->sprite.position.y;
    component->motion.origin.z = component->sprite.position.z;
    component->motion.destination.x =
        component->sprite.position.x +
        Div(gSineTable[(component->motion.angle + 64) & 255] * 800, 4096);
    component->motion.destination.y = parent->target->body.position.y + 220;
    component->motion.destination.z =
        component->sprite.position.z + Div(gSineTable[component->motion.angle] * 800, 4096);
    component->motion.delta.x = component->motion.destination.x - component->motion.origin.x;
    component->motion.delta.y = component->motion.destination.y - component->motion.origin.y;
    component->motion.delta.z = component->motion.destination.z - component->motion.origin.z;
    component->motion.thrustUpdate = ActorPhase_AccelerateTurn;
}
