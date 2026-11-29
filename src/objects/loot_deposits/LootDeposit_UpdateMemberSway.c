#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "objects/loot_deposits/callback_pool.h"

extern const s16 gUnk_086149C4[];
// concession-ok(literal-param): arithmetic shift toward zero, a general helper (Math_ShiftTowardZero as a conditional expression) called with different counts
static inline s32 ShiftTowardZero(s32 x, u32 bits)
{
    return x >= 0 ? x >> bits : -((-x) >> bits);
}
static inline s32 WrapAngle(s32 x)
{
    if (x > 128)
        x -= 256;
    else if (x < -128)
        x += 256;
    return x;
}
// confidence=low: rotates the member's offset about its origin and damps its turn step.
void LootDeposit_UpdateMemberSway(struct CallbackPoolEntry *entry)
{
    s32 angle = WrapAngle(entry->sprite.attribute);
    s32 x;
    s32 z;

    if (angle == 0 && entry->motion.x == 0)
        return;
    x = ShiftTowardZero(entry->swayRadius.x * gUnk_086149C4[(entry->sprite.attribute + 64) & 255],
                        12) +
        ShiftTowardZero(entry->swayRadius.z * gUnk_086149C4[entry->sprite.attribute], 12);
    z = ShiftTowardZero(-(entry->swayRadius.x * gUnk_086149C4[entry->sprite.attribute]), 12) +
        ShiftTowardZero(entry->swayRadius.z * gUnk_086149C4[(entry->sprite.attribute + 64) & 255],
                        12);
    entry->sprite.position.x = entry->savedPosition.x + x;
    entry->sprite.position.z = z + entry->savedPosition.z;
    if (entry->motion.x == 0) {
        if (angle > 0)
            entry->sprite.attribute--;
        else
            entry->sprite.attribute++;
    } else {
        entry->sprite.attribute += entry->motion.x;
        if (entry->motion.x > 0) {
            if (angle > entry->motion.x)
                entry->motion.x *= -1;
        } else {
            if (angle < entry->motion.x) {
                entry->motion.x *= -1;
                entry->motion.x = ShiftTowardZero(entry->motion.x, 1);
            }
        }
    }
}
