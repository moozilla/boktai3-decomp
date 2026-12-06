#include "player/cues/player_cue_coordinates.h"
#include "player/effects/spiral_trail.h"
#include "player/player.h"
// Advances the trail sprite following the parent and emits orbit particles until the fade limit then rewinds it

void SpiralTrail_UpdateSprite(struct SpiralTrailTask *p)
{
    if (p->sprite.active) {
        if (p->timer < p->fadeLimit && p->parentMode != p->parent->tetherMode)
            p->timer = p->fadeLimit;
        if (++p->timer < p->fadeLimit) {
            SpiralTrail_AdvanceFrame(&p->sprite);
            p->sprite.drawable.position = PlayerCue_Coordinates(p->parent)->position;
            p->sprite.drawable.position.x += p->offset.x;
            p->sprite.drawable.position.y += p->offset.y;
            p->sprite.drawable.position.z += p->offset.z;
            if (p->mode == 1 && p->timer < p->emissionLimit)
                SpiralTrail_EmitOrbitParticle(p, &p->sprite.drawable.position);
        } else {
            SpiralTrail_RewindFrame(&p->sprite);
        }
    }
}
