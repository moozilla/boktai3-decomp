#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"
#include "engine/input.h"
#include "engine/ram.h"
#include "link/wireless/random.h"
s32 Mod(s32, s32);
u32 HomingProjectile_GetActiveCount(void);
static inline u32 NextRandom(const u16 *table)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(const u16 *)(gRandomIndex * 2 + (u32)table);
}
static inline s32 RandomModulo(s32 divisor)
{
    s32 bound = divisor;
    return Mod(NextRandom(gRandomTable), bound);
}
void PlayerClone_BeginActiveReactions(void);
u32 PlayerClone_GetActiveCount(void);
void Player_SetScriptToggle(void);
void Player_ClearScriptToggle(void);
// confidence=low: repeated relocations followed by clone-pool activation; attack label tentative.
void Ratatosk_UpdateShadowPuppeteer(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    s32 x;
    s32 z;
    if (Ratatosk_ConsumeActionEntry(p) == 1) {
        if (p->healthPhase > 0) {
            Ratatosk_SetAnimation(q, RATATOSK_MOVE_CHAKRAM);
            p->sequence = 0;
        } else {
            Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUMMON_LASH);
            p->sequence = 1;
        }
        p->sequence = 0;
        p->repeat = 0;
    }
    switch (p->sequence) {
        case 0:
            if (q->base.actionFinished) {
                p->sequence = 1;
                Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUMMON_LASH);
            }
            break;
        case 1:
            if (q->base.actionFinished) {
                p->sequence = 2;
                Ratatosk_SetAnimation(q, RATATOSK_MOVE_DASH);
                p->cloneTimer = 0;
            }
            break;
        case 2:
            if (q->base.actionFinished) {
                if (++p->repeat > 5) {
                    p->sequence = 3;
                    Ratatosk_SetAnimation(q, RATATOSK_MOVE_RAISE_RING_FLASH);
                    p->duration = 128;
                    x = 1060;
                    x += RandomModulo(2230);
                    p->base.body.position.x = x;
                    z = 1320;
                    z += RandomModulo(1710);
                    p->base.body.position.z = z;
                } else {
                    p->duration = 32;
                    p->destination = *(Mod(RANDOM_NEXT(), 9) + p->points);
                    Ratatosk_SetAnimation(q, RATATOSK_MOVE_DASH);
                }
            }
            break;
        case 3:
            if (p->frameDamage > 0) {
                p->pendingAttack = 1;
                PlayerClone_BeginActiveReactions();
            }
            if (PlayerClone_GetActiveCount() == 0) {
                p->sequenceDone = 1;
                p->flashTimer = 60;
                Player_SetScriptToggle();
            } else {
                Player_ClearScriptToggle();
            }
            p->cloneTimer++;
            break;
    }
}
