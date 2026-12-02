#include "monsters/popbud/popbud_playback.h"
#include "engine/engine.h"

s32 Popbud_OnTaskDestroy(void *object)
{
    struct PinkSpineState *actor = object;
    Sprite_Remove(&actor->sprite);
}
