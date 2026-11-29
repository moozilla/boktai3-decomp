#include "global.h"
#include "gba/macro.h"
#include "gba/syscall.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "objects/loot_deposits/callback_pool.h"
#include "player/player.h"

extern const s16 gUnk_086149C4[];
// concession-ok(literal-param): arithmetic shift toward zero, a general helper (Math_ShiftTowardZero as a conditional expression) called with different counts
static inline s32 ShiftTowardZero(s32 x, u32 bits)
{
    return x >= 0 ? x >> bits : -((-x) >> bits);
}
static inline void ClearPosition(struct ContactPosition *position)
{
    CpuFill32(0, position, sizeof(*position));
}

static inline u32 LootDeposit_TestPlayerFlag(const struct Player *player, u8 mask)
{
    return mask & player->statusFlags;
}
// confidence=low: starts a sway and advances the group member when the nearby player moves.
void LootDeposit_UpdateMemberProximity(void *unused, struct CallbackPoolEntry *entry)
{
    if (entry->defeated) {
        s32 x;
        s32 z;
        entry->frame = 0;
        entry->sprite.flags = (entry->sprite.flags & ~1) | 2;
        entry->defeated = 0;
        ClearPosition(&entry->swayRadius);
        entry->swayRadius.x = 41;
        entry->swayRadius.z = 148;
        x = ShiftTowardZero(
                entry->swayRadius.x * gUnk_086149C4[(entry->sprite.attribute + 64) & 255], 12) +
            ShiftTowardZero(entry->swayRadius.z * gUnk_086149C4[entry->sprite.attribute], 12);
        z = ShiftTowardZero(-(entry->swayRadius.x * gUnk_086149C4[entry->sprite.attribute]), 12) +
            ShiftTowardZero(
                entry->swayRadius.z * gUnk_086149C4[(entry->sprite.attribute + 64) & 255], 12);
        entry->sprite.position.x = entry->savedPosition.x + x;
        entry->sprite.position.z = z + entry->savedPosition.z;
    }
    if (entry->frame & 1) {
        if (LootDepositFeedback_IsPlayerInsideOriginRange(entry)) {
            if (!LootDeposit_TestPlayerFlag(gPlayers[0], 8)) {
                s32 active;
                if (gPlayerPassageState && !gPlayerInteractionMode)
                    active = 1;
                else
                    active = 0;
                if (!active && gPlayers[0]->actionMode != 3) {
                    if (entry->previousDistanceSquared != entry->distanceSquared &&
                        entry->motion.x == 0) {
                        entry->motion.x = 4;
                        entry->health--;
                        if (entry->health <= 0) {
                            entry->callbackIndex = 3;
                            entry->defeated = 1;
                            return;
                        }
                        Sound_PlaySong(0x3C9);
                    }
                }
            }
        }
    }
    LootDeposit_UpdateMemberSway(entry);
    entry->frame++;
}
