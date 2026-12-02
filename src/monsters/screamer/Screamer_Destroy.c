#include "monsters/screamer/screamer_state.h"
#include "engine/engine.h"

s32 Screamer_Destroy(void *object)
{
    struct ScreamerState *actor = object;
    Sprite_Remove(&actor->sprite);
}
