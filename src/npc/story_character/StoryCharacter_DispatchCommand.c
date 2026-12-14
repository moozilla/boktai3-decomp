#include "global.h"

void Actor_DispatchPrimaryState(u32, u32);

void StoryCharacter_DispatchCommand(u32 context, u32 character)
{
    Actor_DispatchPrimaryState(context, character);
}
