#include "global.h"
#include "player/player.h"
#include "engine/ram.h"
#include "player/player_timed_cue.h"
void Player_EmitQueuedEffects(struct Player *);
void Player_StopActionSounds(struct Player *);
void Player_RestoreCameraFollow(struct Player *);
void Player_EnterKindFour(struct Player *p)
{
    s32 i;
    if (p->actionMode == 3 || p->actionMode == 4 || p->actionMode == 5) {
        p->modeChangePending = 1;
        p->pendingActionMode = 1;
    }
    p->facing |= 1;
    if (p->facing > 4) {
        p->heading = (8 - p->facing) >> 1;
        p->side = 1;
    } else {
        p->heading = p->facing >> 1;
        p->side = 0;
    }
    p->kind = 4;
    p->tetherPhase = 0;
    p->tetherFrame = 0;
    p->positionResetValue = 0;
    p->actionRequest.latched = 0;
    gPlayerSolarActionPending = 0;
    Player_SetTimedCue(0, 0);
    Player_EmitQueuedEffects(p);
    p->sceneMode = 0;
    p->unk536 = 0;
    p->active = 0;
    for (i = 0; i < 2; i++)
        p->scriptStatus[i] = 0;
    Player_StopActionSounds(p);
    if (p->cameraOffsetActive)
        Player_RestoreCameraFollow(p);
}
