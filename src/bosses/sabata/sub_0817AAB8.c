#include "global.h"
#include "npc/story_character/state_actor.h"

bool32 sub_0817AAB8(struct StateActor *p)
{
    if (p->health <= 0)
        return TRUE;
    return FALSE;
}
