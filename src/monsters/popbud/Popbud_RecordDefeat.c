#include "system/game_state/enemy_defeats.h"
#include "global.h"
#include "engine/engine.h"
#include "monsters/popbud/popbud_playback.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void Popbud_RecordDefeat(struct PinkSpineState *popbud)
{
    s32 values[8];
    struct ScriptUtilityArguments args;

    if (popbud->f158) {
        values[0] = popbud->sprite.position.x;
        values[1] = popbud->sprite.position.y;
        values[2] = popbud->sprite.position.z;
        values[3] = popbud->f14C;
        values[4] = popbud->f150;
        values[5] = popbud->f154;
        values[6] = popbud->f144;
        values[7] = (s32)popbud->f140;
        args.count = 8;
        args.values = values;
        Script_Call(popbud->f158, &args);
    }
    Bestiary_UnlockEntry(2);
    if (popbud->f144 & 1) {
        Player_AddExperience(popbud->f13C);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(0x80, &gGameState->defeats.popbud);
    }
}
