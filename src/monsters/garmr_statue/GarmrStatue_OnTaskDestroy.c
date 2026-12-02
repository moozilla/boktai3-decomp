#include "monsters/garmr_statue.h"
#include "engine/engine.h"

s32 GarmrStatue_OnTaskDestroy(void *object)
{
    struct GarmrStatue *actor = object;
    Sprite_Remove(&actor->sprite.display);
}
