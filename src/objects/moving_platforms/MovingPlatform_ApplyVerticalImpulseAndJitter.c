#include "objects/moving_platforms/named_object.h"
#include "engine/math/monster_particle_random.h"
#include "objects/moving_platforms/named_object_flags.h"

s32 Div(s32, s32);
s32 Mod(s32, s32);

void MovingPlatform_ApplyVerticalImpulseAndJitter(struct NamedObject *object)
{
    if (object->verticalImpulse < 0) {
        object->sprite.position.y += object->verticalImpulse;
        object->verticalImpulse = Div(object->verticalImpulse, 2);
    }
    if (!NamedObjectFlags_Has(0x80, &object->flags)) {
        if (!NamedObjectFlags_Has(0x20, &object->flags))
            return;
        object->sprite.position.x += Mod(ParticleRandom_ReadDirectSample(gRandomTable), 12) - 6;
        object->sprite.position.y += ParticleRandom_ReadDirectSample(gRandomTable) & 3;
        object->sprite.position.z += Mod(ParticleRandom_ReadDirectSample(gRandomTable), 12) - 6;
    }
    MovingPlatform_DisableFlags(0x20, object);
}
