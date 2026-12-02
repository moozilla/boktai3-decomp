#include "monsters/cannons/plasma_cannon.h"
#include "engine/engine.h"

s32 PlasmaCannon_OnTaskDestroy(void *object)
{
    struct OrangeSpineActor *actor = object;
    Sprite_Remove(&actor->sprite.display);
}
