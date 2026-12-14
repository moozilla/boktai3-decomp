#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"
#include "engine/video/render.h"

void TransientSprite_Spawn(void *, void *, s32, s32, s32, s32);

/* Leave an afterimage of the half's sprite while its trail is on. */
void Vanargand_EmitPartTrail(struct PairedSceneHalf *p)
{
    if (gEnginePauseFlags <= 0 && p->trailEnabled)
        TransientSprite_Spawn(p, &p->graphics, 8, 0x200, -1, 0);
}
