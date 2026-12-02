#include "monsters/axe_armor/axe_armor.h"
#include "engine/engine.h"

s32 AxeArmor_Destroy(void *object)
{
    struct AxeArmor *actor = object;
    Sprite_Remove(&actor->sprite);
}
