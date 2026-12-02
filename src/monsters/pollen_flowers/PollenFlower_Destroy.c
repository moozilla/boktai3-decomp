#include "monsters/pollen_flower.h"
#include "engine/engine.h"

s32 PollenFlower_Destroy(void *object)
{
    struct PollenFlower *actor = object;
    Sprite_Remove(&actor->sprite);
}
