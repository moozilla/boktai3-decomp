#include "global.h"
#include "player/player.h"
u32 LinkPlayer_GetInitialActionCount(struct Player *, const struct PlayerActionConfig *);
void LinkPlayer_InstallWeaponHitCallbacks(struct Player *, const struct PlayerActionConfig *);
void LinkPlayer_InitAttackCollider(struct Player *);
void Player_UpdateChargedDashAttack(void);
extern void (*const gLinkPlayerActionCallbacks[])(void);
void Player_InitializeActionState(struct Player *s, const struct PlayerActionConfig *config)
{
    s->statModifierContext.actionKind = config->kind;
    s->statModifierContext.actionDuration = config->duration;
    s->statModifierContext.actionPhase = LinkPlayer_GetInitialActionCount(s, config);
    s->statModifierContext.actionTimer = 0;
    LinkPlayer_InstallWeaponHitCallbacks(s, config);
    if (s->statModifierContext.actionKind == 0x30)
        s->actionCallback = Player_UpdateChargedDashAttack;
    else
        s->actionCallback = gLinkPlayerActionCallbacks[s->statModifierContext.statBOverrideEnabled];
    LinkPlayer_InitAttackCollider(s);
}
