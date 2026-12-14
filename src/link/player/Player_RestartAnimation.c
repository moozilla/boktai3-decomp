#include "player/cues/player_cue_coordinates.h"
#include "scene/collision/contact_swarm.h"
#include "player/cutscene/player_cue_sequence.h"
#include "player/player.h"

void Player_SetState(struct Player *, s32, s32);
void Player_RestartAnimation(struct Player *p)
{
    p->statusFlags &= ~1;
    if (p->state)
        Player_SetState(p, 0, 0);
    Anim_SetSequence(&p->cueCollider.sequence, p->cueCollider.sideResource, 0, p->heading, p->side);
    PlayerCue_StepSequence(&PlayerCue_Coordinates(p)->secondarySprite,
                           &p->cueCollider.sequence);
}
