#define PlayerStatEffect_SetPhase PlayerBurst_SetStateCallback
#define gEngineFlags              gUnk_030053F4
#include "global.h"
#include "player.h"
struct PlayerStatEffect {
    u8 task[0x18];
    struct Player *player;
    u8 unknown1C[0xD8];
    u16 step;
    u16 targetStat;
};
void PlayerTransition_LoadAnimation(struct PlayerStatEffect *);
void PlayerTransition_InitCollider(struct PlayerStatEffect *);
void PlayerBurst_InitializeParticles(struct PlayerStatEffect *);
void PlayerOrbitEffect_UpdateIntro(struct PlayerStatEffect *);
void PlayerBurst_SetStateCallback(struct PlayerStatEffect *, void (*)(struct PlayerStatEffect *));
extern u32 gUnk_030053F4;
s32 Div(s32, s32);
s32 PlayerStatEffect_Initialize(struct PlayerStatEffect *p, struct Player *player)
{
    p->player = player;
    PlayerTransition_LoadAnimation(p);
    PlayerTransition_InitCollider(p);
    PlayerBurst_InitializeParticles(p);
    PlayerBurst_SetStateCallback(p, PlayerOrbitEffect_UpdateIntro);
    gUnk_030053F4 |= 1;
    p->targetStat = p->player->currentStatA >> 1;
    if (p->targetStat == 0)
        p->targetStat = 1;
    p->step = Div(p->player->currentStatA - p->targetStat, 72) + 1;
    return 0;
}
