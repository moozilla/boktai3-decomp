#include "monsters/statue.h"
#include "engine/engine.h"

s32 Statue_Destroy(void *object)
{
    struct Statue *actor = object;
    Sprite_Remove(&actor->sprite);
}
