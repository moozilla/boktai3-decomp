#include "monsters/poison_hand.h"
#include "engine/engine.h"

s32 PoisonHand_Destroy(void *object)
{
    struct PoisonHand *actor = object;
    Sprite_Remove(&actor->sprite);
}
