#include "monsters/skeleton/enemy_defeat_statistics.h"
#include "system/game_state/game_state.h"
#include "monsters/ivy/phase_object.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateBodyPaletteRestore(void *);
void ChildGroup_ShowDamageNumber(void *, u32, u32);
void Ivy_UpdateDefeatBurst(void);
static inline s32 clamp(s32 v)
{
    if (v > 9999)
        v = 9999;
    else if (v < 0)
        v = 0;
    return v;
}

static inline void IncrementCounter(u16 *value)
{
    *value = (s16)*value < 9999 ? *value + 1 : 9999;
}
void Sword_UpdateDamage(struct SwordTask *sword)
{
    if (sword->body.responseValue)
        sword->body.responseValue--;
    Sword_UpdateBodyPaletteRestore(sword);
    if (sword->damageKind) {
        sword->health = (u16)sword->health - sword->damage;
        if (sword->health < 0) {
            sword->damage += sword->health;
            sword->health = 0;
        }
        ChildGroup_ShowDamageNumber(sword, (u16)sword->damageKind, 0);
        sword->damageKind = 0;
        sword->damage = 0;
        if (sword->health <= 0) {
            do {
                u32 flags;
                PhaseObject_EnterMode((void *)sword, 1, 6);
                sword->update = Ivy_UpdateDefeatBurst;
                IncrementCounter(&gGameState->counter87C);
                IncrementCounter(&gGameState->counter538);
                flags = sword->body.reactionFlags;
                do {
                    IncrementCounter(
                        (u16 *)&((struct EnemyDefeatStatistics *)gGameState)->unknown548);
                    if (flags & 0x80) {
                        gGameState->targetFlagBonuses[0] =
                            clamp(gGameState->targetFlagBonuses[0] + 1);
                    } else if (flags & 0x100) {
                        gGameState->targetFlagBonuses[1] =
                            clamp(gGameState->targetFlagBonuses[1] + 1);
                    } else if (flags & 0x200) {
                        gGameState->targetFlagBonuses[2] =
                            clamp(gGameState->targetFlagBonuses[2] + 1);
                    } else if (flags & 0x400) {
                        gGameState->targetFlagBonuses[3] =
                            clamp(gGameState->targetFlagBonuses[3] + 1);
                    } else if (flags & 0x800) {
                        gGameState->targetFlagBonuses[4] =
                            clamp(gGameState->targetFlagBonuses[4] + 1);
                    }
                } while (0);
            } while (0);
        }
    }
}
