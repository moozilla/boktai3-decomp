#include "monsters/ooze.h"
#include "engine/engine.h"

s32 Ooze_Destroy(void *object)
{
    struct Ooze *actor = object;
    Sprite_Remove(&actor->sprite);
}
