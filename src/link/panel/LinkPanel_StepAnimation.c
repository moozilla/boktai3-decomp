#include "global.h"
#include "engine/video/anim_sprite.h"
// Steps an animation sprite and returns true when it finished or is hidden
s32 Anim_Step(void *, void *);

bool32 LinkPanel_StepAnimation(struct AnimSprite *sprite, void *resource)
{
    s32 result = Anim_Step(sprite, resource);

    if ((sprite->status & 1) || result)
        return TRUE;
    return FALSE;
}
