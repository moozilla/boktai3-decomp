#include "global.h"
#include "monsters/sword/sword_orbit.h"
#include "monsters/sword/sword_task.h"
#include "player/player.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"

// confidence=low: computes a target-relative endpoint before accelerating the turn.
extern const s16 gUnk_086149C4[];
s32 Math_Atan2(s32, s32);
s32 Div(s32, s32);
void ActorPhase_AccelerateTurn(struct SwordComponent *);

void Sword_BeginTargetOrbit(struct SwordComponent *component)
{
    struct SwordTask *parent = component->parent;
    struct Player *target = parent->target;
    s32 angle;
    s32 choice;

    angle = Math_Atan2(target->position.x - component->sprite.position.x,
                       target->position.z - component->sprite.position.z);
    component->angle = angle;
    {
        s32 rotation = 0xa0 - angle;
        component->targetAngle = rotation;
    }
    gRandomIndex = (gRandomIndex + 1) & 1023;
    {
        u32 offset = gRandomIndex * 2;
        const u16 *table = (const u16 *)RANDOM_TABLE_ADDR;
        choice = *(const u16 *)(offset + (u32)table);
    }
    choice &= 1;
    component->orbitDirection = Sword_OrbitDirection(choice);
    component->turnSteps = 1;

    component->origin.x = component->sprite.position.x;
    component->origin.y = component->sprite.position.y;
    component->origin.z = component->sprite.position.z;
    component->destination.x = component->sprite.position.x +
                               Div(gUnk_086149C4[(component->angle + 64) & 255] * 800, 4096);
    component->destination.y = parent->target->position.y + 220;
    component->destination.z =
        component->sprite.position.z + Div(gUnk_086149C4[component->angle] * 800, 4096);
    component->delta.x = component->destination.x - component->origin.x;
    component->delta.y = component->destination.y - component->origin.y;
    component->delta.z = component->destination.z - component->origin.z;
    component->thrustUpdate = ActorPhase_AccelerateTurn;
}
