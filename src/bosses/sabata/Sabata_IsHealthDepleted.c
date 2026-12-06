#include "global.h"
#include "npc/story_character/state_actor.h"
// returns TRUE when the actor health is zero or below; Sabata unit decision helper

bool32 Sabata_IsHealthDepleted(struct StateActor *p)
{
    if (p->health <= 0)
        return TRUE;
    return FALSE;
}
