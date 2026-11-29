#include "global.h"
#include "player/player.h"
#include "bosses/vanargand/vanargand_projectiles.h"

extern const s16 gUnk_086149C4[];
u32 Player_IsStatusBit3ActionActive(u32 x);
void Sound_PlaySong(u32);
s32 Player_SelectLockedTurnDirection(struct Player *);

void Player_UpdateLockedMovement(struct Player *p)
{
    if (p->movementVelocityLocked) {
        if (!Player_IsStatusBit3ActionActive(p->movementStatus)) {
            p->lockedSoundPlayed = 0;
            p->lockedSoundTimer = 0;
            p->movementVelocityLocked = 0;
        } else if (p->movementContactFlags & 1) {
            if (p->lockedFacing & 1) {
                p->lockedSoundPlayed = 0;
                p->lockedSoundTimer = 0;
                p->movementVelocityLocked = 0;
            } else {
                u32 angle;
                p->lockedFacing = Player_SelectLockedTurnDirection(p);
                angle = ((p->lockedFacing + 5) & 7) * 32;
                p->lockedVelocity.x =
                    VanargandProjectile_Scale(gUnk_086149C4[(angle + 64) & 255] * 10);
                p->lockedVelocity.z = VanargandProjectile_Scale(gUnk_086149C4[angle] * 10);
            }
        } else if (!p->lockedSoundPlayed) {
            if (p->lockedSoundTimer) {
                Sound_PlaySong(0x335);
                p->lockedSoundPlayed = 1;
            } else {
                p->lockedSoundTimer++;
            }
        }
    } else if (Player_IsStatusBit3ActionActive(p->movementStatus)) {
        if ((u8)(p->tetherMode - 1) <= 1 ||
            (p->tetherMode == 6 && (s16)p->directionHistory[0] >= 0)) {
            u32 angle;
            p->movementVelocityLocked = 1;
            p->lockedFacing = p->facing;
            angle = ((p->lockedFacing + 5) & 7) * 32;
            p->lockedVelocity.x = VanargandProjectile_Scale(gUnk_086149C4[(angle + 64) & 255] * 10);
            p->lockedVelocity.z = VanargandProjectile_Scale(gUnk_086149C4[angle] * 10);
        } else if (p->tetherMode == 3 && p->tetherPhase == 5 && p->contactMagnitude) {
            u32 angle;
            p->movementVelocityLocked = 1;
            p->lockedFacing = (p->facing + 4) & 7;
            angle = ((p->lockedFacing + 5) & 7) * 32;
            p->lockedVelocity.x = VanargandProjectile_Scale(gUnk_086149C4[(angle + 64) & 255] * 10);
            p->lockedVelocity.z = VanargandProjectile_Scale(gUnk_086149C4[angle] * 10);
        }
    }
}
