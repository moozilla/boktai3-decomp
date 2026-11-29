#include "effects/sprites/sprite_effect_controller.h"
/* The resource loader consumes r1 as the graphics ID; the prior one-argument
 * declaration happened to leave that argument register untouched. */
void *SpriteEffectController_LoadSpriteResources(struct SpriteEffectController *slot,
                                                 s32 graphicsId, u32 context)
{
    struct SpriteEffectSequenceDrawable *sprite = slot->drawable;

    AnimData_Load(&sprite->resource, graphicsId);
    return ScriptProc_Start(0x922e, context);
}
