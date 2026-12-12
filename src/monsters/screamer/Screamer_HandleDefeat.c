#include "system/game_state/enemy_defeats.h"
#include "global.h"
#include "engine/engine.h"
#include "monsters/screamer/screamer_state.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void Screamer_HandleDefeat(struct ScreamerState *screamer)
{
    s32 values[8];
    struct ScriptUtilityArguments args;

    if (screamer->f214) {
        values[0] = screamer->sprite.position.x;
        values[1] = screamer->sprite.position.y;
        values[2] = screamer->sprite.position.z;
        values[3] = screamer->f208;
        values[4] = screamer->f20C;
        values[5] = screamer->f210;
        values[6] = screamer->f200;
        values[7] = (s32)screamer->f1F8;
        args.count = 8;
        args.values = values;
        Script_Call(screamer->f214, &args);
    }
    Bestiary_UnlockEntry(33);
    if (screamer->f200 & 1) {
        Player_AddExperience(screamer->f1F0);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(screamer->bodyReactionFlags, &gGameState->defeats.screamer);
    }
}
