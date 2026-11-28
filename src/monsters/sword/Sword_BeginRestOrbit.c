#include "global.h"
#include "monsters/sword/sword_orbit.h"
#include "monsters/sword/sword_task.h"
#include "player/player.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"

extern const s16 gUnk_086149C4[];
s32 Div(s32, s32);
void Ivy_BeginChildPulse(struct SwordComponent *);

// confidence=low: positions components around their parent; the resting-state role is tentative.
void Sword_BeginRestOrbit(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component, 1)) {
        struct SwordTask *parent = component->parent;
        s32 choice;

        component->field10A = parent->fieldD14;
        component->orbitAngle = parent->angle + Div(256, parent->count) * component->index;
        component->sprite.position.x =
            parent->sprite.position.x +
            Div(gUnk_086149C4[(component->orbitAngle + 64) & 255] * 200, 4096);
        component->sprite.position.y = parent->target->position.y + 220;
        component->sprite.position.z =
            parent->sprite.position.z + Div(gUnk_086149C4[component->orbitAngle] * 200, 4096);
        component->sprite.flags &= ~1;
        component->sprite.attribute = 128;
        component->sprite.palette = 127;
        component->sprite.paletteVariant = 1;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        {
            u32 offset = gRandomIndex * 2;
            const u16 *table = (const u16 *)RANDOM_TABLE_ADDR;
            choice = *(const u16 *)(offset + (u32)table);
        }
        choice &= 1;
        component->orbitDirection = Sword_OrbitDirection(choice);
        component->target = &parent->sprite.position;
        component->body.flags &= ~4;
        component->attack.flags &= ~4;
        component->body.contactFlags = 16;
        component->attack.contactFlags = 16;
        component->restUpdate = Ivy_BeginChildPulse;
    }
    if (component->restUpdate)
        Callback_InvokeActor(component, component->restUpdate);
}
