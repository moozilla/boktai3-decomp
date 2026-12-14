#include "global.h"

void StoryCharacter_DispatchCommand(u32, u32);

s32 StoryCharacter_OnCommand(u32 context, u32 character)
{
    StoryCharacter_DispatchCommand(context, character);
    return 0;
}
