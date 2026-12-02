#include "monsters/muspell_head.h"
#include "engine/engine.h"

s32 MuspellHead_Destroy(void *object)
{
    struct MuspellHead *actor = object;
    Sprite_Remove(&actor->sprite);
}
