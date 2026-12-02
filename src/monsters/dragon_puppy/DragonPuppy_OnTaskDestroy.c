#include "monsters/dragon_puppy.h"
#include "engine/engine.h"

s32 DragonPuppy_OnTaskDestroy(void *object)
{
    struct DragonPuppy *actor = object;
    Sprite_Remove(&actor->sprite);
}
