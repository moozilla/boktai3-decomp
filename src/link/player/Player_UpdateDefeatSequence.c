#include "global.h"
#include "player/player.h"
void Player_SetState(struct Player *, u32, u32);
void Player_PlayLocalSong(s32, u32);
void Player_SetSecondaryActionFlags(struct Player *, u32);
s32 ActorVariant_GetTableValue(u32, s32);
void Player_SetAnimationIndex(struct Player *, s32, s32);
void SelectionSlots_ClearValue(void *, u32);
void Player_RestoreLinkedActionState(struct Player *);
void Player_UpdateDefeatSequence(struct Player *p)
{
    Player_SetSecondaryActionFlags(p, 4);
    switch (p->statePhase) {
        case 0:
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x29), 0x40);
            p->terrainRecoveryCounter = 0;
            p->body.movementProbe = NULL;
            SelectionSlots_ClearValue(&p->body.position, p->slot);
            Player_PlayLocalSong(p->slot, 0x1AD);
            Player_SetState(p, 0x21, 1);
            break;
        case 1:
            p->stateFrame++;
            if (p->stateFrame > 5) {
                p->terrainRecoveryCounter = 0;
                Player_PlayLocalSong(p->slot, 0x1AF);
                Player_SetState(p, 0x21, 2);
            }
            break;
        case 2:
            Player_SetAnimationIndex(p, 0x2C, 0x40);
            p->terrainRecoveryCounter -= 30;
            if (++p->stateFrame > 8) {
                p->life = 0;
                p->terrainRecoveryCounter = 0;
                Player_SetSecondaryActionFlags(p, 1);
                Player_SetState(p, 0x21, 3);
            }
            break;
        case 3:
            Player_SetSecondaryActionFlags(p, 1);
            p->stateFrame++;
            if (p->stateFrame > 0x3B)
                Player_RestoreLinkedActionState(p);
            break;
    }
}
