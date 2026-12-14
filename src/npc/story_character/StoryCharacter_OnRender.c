#include "global.h"

void Actor_UpdateVisibilityAndShadow(u32, u32);

s32 StoryCharacter_OnRender(u32 context, u32 character)
{
    Actor_UpdateVisibilityAndShadow(context, character);
    return 0;
}
