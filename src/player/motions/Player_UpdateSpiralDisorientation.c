#include "player/cues/player_cue_coordinates.h"
#include "player/cues/player_cue.h"
#include "player/player_status_flags.h"
#include "engine/video/render.h"
#include "player/cutscene/player_cue_sequence.h"
// confidence=low: action pulses a spiral effect while alternating the folded facing.

u32 Player_ConsumeStateEntry(struct Player *);
void Player_EmitQueuedEffects(struct Player *);
void Player_NotifyActionCategories(struct Player *);
void SpiralTrail_CreateWithParticles(struct Player *, s32, s32, s32, s32);
void Player_AddControlFlags(struct Player *, u32);
s32 Player_SetAnimation(struct Player *, s32, s32, s32);
void ActorSequence_Begin(struct Player *, s32, s32);
void Player_UpdateFacingSide(struct Player *);
void Sound_PlaySong(u32);
void Player_UpdateSpiralDisorientation(struct Player *p)
{
    if (Player_ConsumeStateEntry(p) || !p->tetherFrame) {
        if (p->side)
            p->facing = 7 - p->heading * 2;
        else
            p->facing = p->heading * 2 + 1;
        p->actionEighteenDuration = 0;
        Player_EmitQueuedEffects(p);
        Player_NotifyActionCategories(p);
        Sound_PlaySong(0x39A);
        SpiralTrail_CreateWithParticles(p, 1, 0, 32, 56);
    }
    Player_AddStatusFlags(p, 0x100000);
    if ((p->tetherFrame & 7) < 7 - (p->tetherFrame >> 2)) {
        if (p->facing > 3) {
            p->heading = (7 - p->facing) >> 1;
            p->side = 1;
        } else {
            p->heading = p->facing >> 1;
            p->side = 0;
        }
    } else {
        Player_AddControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE | PLAYER_CONTROL_SHOW_SECONDARY);
        p->animation.position = PlayerCue_Coordinates(p)->position;
        if (p->facing > 4) {
            p->heading = 8 - p->facing;
            p->side = 1;
        } else {
            p->heading = p->facing;
            p->side = 0;
        }
    }
    Player_SetAnimation(p, 0x9A, 64, 1);
    p->animation.paletteBank = 0x16F;
    p->animation.palette = (u16 *)(gPaletteBankData + (p->animation.paletteBank << 5));
    Anim_SetSequence(&p->cueCollider.sequence, p->cueCollider.setupResource, 0, p->heading,
                     p->side);
    PlayerCue_StepSequence(&PlayerCue_Graphics(p)->sprite, &p->cueCollider.sequence);
    p->actionEighteenParameter = 0x2DD;
    if ((p->actionEighteenDuration += 3) > 32)
        p->actionEighteenDuration = 32;
    if (++p->tetherFrame > 31) {
        p->modeChangePending = 1;
        p->pendingActionMode = 1;
        Player_UpdateFacingSide(p);
        ActorSequence_Begin(p, 0, 0);
    }
}
