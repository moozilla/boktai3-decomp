#include "global.h"
#include "player/player.h"
#include "player/player_slot_status.h"
u8 *Player_GetSpecialAttackDescriptor(s32 idx);
s32 Player_GetAttackElementType(u32 x);
void Projectile_InitializeParams(u8 *);
void Projectile_SetFlightParams(u8 *, u16, u16, u8, u32);
void Projectile_SetCollisionSize(u8 *, u16, u16, u16);
void Projectile_SetTypeAndElement(u8 *, u32, u32);
void Projectile_SetVariant(u8 *, u16);

void Player_ConfigureActionSelectionDisplay(struct Player *p)
{
    u32 selection;
    u8 heading;

    Player_GetSpecialAttackDescriptor(p->statModifierContext.actionKind);
    Projectile_InitializeParams(p->statModifierContext.actionSelectionDisplay);
    if (!p->statModifierContext.statBOverrideEnabled && p->actionMode != PLAYER_MODE_SABATA) {
        if (!p) {
            selection = 1;
        } else {
            u32 flags = Player_ReadStatusBits(&p->statBonusFlags, 0x10000000);

            selection = 7;
            if (!flags)
                selection = 1;
        }
        Projectile_SetVariant(p->statModifierContext.actionSelectionDisplay, 1);
    } else if (p->actionMode == PLAYER_MODE_SABATA) {
        Projectile_SetVariant(p->statModifierContext.actionSelectionDisplay, 1);
        selection = 1;
    } else {
        selection = p->statModifierContext.actionKind - 1;
        Projectile_SetVariant(p->statModifierContext.actionSelectionDisplay, 0);
    }
    if (!p->statModifierContext.statBOverrideEnabled)
        Projectile_SetTypeAndElement(p->statModifierContext.actionSelectionDisplay, selection, 0);
    else
        Projectile_SetTypeAndElement(
            p->statModifierContext.actionSelectionDisplay, selection,
            Player_GetAttackElementType(p->statModifierContext.statBOverrideMode));
    heading = gPlayers[0]->body.direction;
    Projectile_SetFlightParams(p->statModifierContext.actionSelectionDisplay, 0, 60, heading, 24);
    Projectile_SetCollisionSize(p->statModifierContext.actionSelectionDisplay, 16, 100, 16);
}
