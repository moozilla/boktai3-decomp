#include "global.h"
#include "monsters/sword/sword_orbit.h"
#include "monsters/sword/sword_task.h"
#include "player/player.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"

extern s16 gSineTable[];
s32 Div(s32, s32);
void Sword_BeginChildPulse(struct SwordComponent *);

// confidence=low: positions components around their parent; the resting-state role is tentative.
void Sword_BeginRestOrbit(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component)) {
        struct SwordTask *parent = component->motion.parent;

        component->motion.field10A = parent->fieldD14;
        component->motion.orbitAngle =
            parent->angle + Div(256, parent->count) * component->motion.index;
        component->sprite.position.x =
            parent->sprite.position.x +
            Div(gSineTable[(component->motion.orbitAngle + 64) & 255] * 200, 4096);
        component->sprite.position.y = parent->target->body.position.y + 220;
        component->sprite.position.z =
            parent->sprite.position.z + Div(gSineTable[component->motion.orbitAngle] * 200, 4096);
        component->sprite.flags &= ~1;
        component->sprite.attribute = 128;
        component->sprite.palette = 127;
        component->sprite.paletteVariant = 1;
        component->motion.orbitDirection =
            Sword_OrbitDirection(ParticleRandom_ReadSample((const u16 *)RANDOM_TABLE_ADDR) & 1);
        component->motion.target = &parent->sprite.position;
        component->body.flags &= ~4;
        component->attack.flags &= ~4;
        component->body.contactFlags = 16;
        component->attack.contactFlags = 16;
        component->motion.restUpdate = Sword_BeginChildPulse;
    }
    if (component->motion.restUpdate)
        Callback_InvokeActor(component, component->motion.restUpdate);
}
