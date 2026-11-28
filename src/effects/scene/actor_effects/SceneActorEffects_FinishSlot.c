#include "global.h"
#include "effects/scene/effect_part.h"

void SceneActorEffects_FinishSlot(struct EffectPart *part)
{
    part->state = 0;
    part->timer = 0;
    part->phase = 10;
    part->sprite.flags |= 1;
}
