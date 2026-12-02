#include "monsters/cannons/vulcan_cannon_worker.h"
#include "engine/engine.h"

s32 VulcanCannon_Destroy(void *object)
{
    struct VulcanCannon *actor = object;
    Sprite_Remove(&actor->display);
}
