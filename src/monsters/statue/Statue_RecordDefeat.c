#include "global.h"
#include "engine/engine.h"
#include "monsters/statue.h"
#include "script/script_utility.h"
#include "system/game_state/game_state.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

static inline s32 clamp(s32 v)
{
    if (v > 9999)
        v = 9999;
    else if (v < 0)
        v = 0;
    return v;
}
/* Capped at 9999; the comparison reads the counter as signed. */
static inline void IncrementCounter(u16 *value)
{
    *value = (s16)*value < 9999 ? *value + 1 : 9999;
}

void Statue_RecordDefeat(struct Statue *statue)
{
    s32 values[8];
    struct ScriptUtilityArguments args;
    u32 script = statue->unknown14C;

    if (script) {
        values[0] = statue->sprite.position.x;
        values[1] = statue->sprite.position.y;
        values[2] = statue->sprite.position.z;
        values[3] = statue->unknown168;
        values[4] = statue->unknown16C;
        values[5] = statue->unknown170;
        values[6] = statue->hitFlags;
        values[7] = (s32)statue->owner;
        args.count = 8;
        args.values = values;
        Script_Call(script, &args);
    }
    Bestiary_UnlockEntry(28);
    if (statue->hitFlags & 1) {
        u16 flags;
        Player_AddExperience(statue->unknown158);
        IncrementCounter(&gGameState->counter87C);
        IncrementCounter(&gGameState->counter538);
        flags = statue->bodyReactionFlags;
        IncrementCounter(&gGameState->counter574);
        if (flags & 0x80) {
            gGameState->targetFlagBonuses[0] = clamp(gGameState->targetFlagBonuses[0] + 1);
        } else if (flags & 0x100) {
            gGameState->targetFlagBonuses[1] = clamp(gGameState->targetFlagBonuses[1] + 1);
        } else if (flags & 0x200) {
            gGameState->targetFlagBonuses[2] = clamp(gGameState->targetFlagBonuses[2] + 1);
        } else if (flags & 0x400) {
            gGameState->targetFlagBonuses[3] = clamp(gGameState->targetFlagBonuses[3] + 1);
        } else if (flags & 0x800) {
            gGameState->targetFlagBonuses[4] = clamp(gGameState->targetFlagBonuses[4] + 1);
        }
    }
}
