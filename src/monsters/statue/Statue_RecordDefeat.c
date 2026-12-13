#include "system/game_state/enemy_defeats.h"
#include "global.h"
#include "engine/engine.h"
#include "monsters/statue.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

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
        Player_AddExperience(statue->unknown158);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(statue->bodyReactionFlags, &gGameState->defeats.statue);
    }
}
