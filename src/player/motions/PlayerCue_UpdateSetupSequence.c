#include "player/player.h"
#include "player/cues/player_cue.h"
#include "player/cutscene/player_cue_sequence.h"

s32 Player_ConsumeStateEntry(struct Player *);

void PlayerCue_UpdateSetupSequence(struct Player *p)
{
    Player_ConsumeStateEntry(p);
    p->statusFlags &= ~1;
    Anim_SetSequence(&p->cueCollider.sequence, p->cueCollider.setupResource, 0, p->heading,
                     p->side);
    PlayerCue_StepSequence(&PlayerCue_Graphics(p)->sprite, &p->cueCollider.sequence);
}
