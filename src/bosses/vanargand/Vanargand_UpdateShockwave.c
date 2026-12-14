#include "bosses/vanargand/vanargand_pair_attack.h"
#include "bosses/vanargand/paired_scene_actor.h"
#include "player/player.h"

s32 Player_RequestTimedReset(struct Player *, u32);
void Sound_PlaySong(u32);
void Vanargand_SetPendingCue(void *, u16);
void Vanargand_UpdateShockwave(struct VanargandPairAttack *p)
{
    s32 callbackResult;
    s32 phase;
    u32 *timer;

    u32 flags = 0x40;
    p->base.actionFlags |= flags;
    Vanargand_SetPendingCue(p, 1);
    callbackResult = p->base.actionTryUpdate(p);
    if ((s16)callbackResult > 0)
        return;
    if (p->base.actionChanged) {
        p->base.actionChanged = callbackResult;
        p->base.reactionPhase = callbackResult;
        p->base.reactionTimer = callbackResult;
    }
    phase = p->base.reactionPhase;
    switch (phase) {
        case 0:
            timer = &p->base.reactionTimer;
            if (*timer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 7);
                (*timer)++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                p->base.reactionPhase = 1;
                *timer = phase;
            }
            break;
        case 1:
            timer = &p->base.reactionTimer;
            if (*timer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 16);
                (*timer)++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                s32 count = ScenePair_CountPositiveCounters(p->pair);
                if (count > 0) {
                    struct Player *player = gPlayers[0];
                    u32 duration = count * 72;
                    Player_RequestTimedReset(player, duration);
                    p->impactShake = duration;
                }
                Sound_PlaySong(0x1BA);
                p->base.reactionPhase = 2;
                *timer = callbackResult;
            }
            break;
        case 2:
            p->base.reactionTimer++;
            if (p->base.reactionTimer > 60) {
                p->base.reactionPhase = 3;
                p->base.reactionTimer = callbackResult;
            }
            break;
        case 3:
            p->base.actionFinished = 1;
            break;
    }
}
