#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void Vanargand_ClearPartContact(struct PairedSceneHalf *part)
{
    part->actionFlags = 0;
}
