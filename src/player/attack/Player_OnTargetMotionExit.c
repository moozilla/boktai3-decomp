#include "player/cues/player_cue.h"
#include "global.h"
#include "player/player.h"

void Player_OnTargetMotionExit(struct Player *p)
{
    p->animation.position = PlayerCue_Coordinates(p)->position;
    AnimSprite_Hide(&p->secondaryAnimation);
}
