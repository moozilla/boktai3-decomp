#include "system/game_state/enemy_defeats.h"
#include "global.h"
#include "engine/engine.h"
#include "monsters/muspell_head.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void MuspellHead_RecordDefeat(struct MuspellHead *head)
{
    s32 values[8];
    struct ScriptUtilityArguments args;

    if (head->optionD) {
        values[0] = head->sprite.position.x;
        values[1] = head->sprite.position.y;
        values[2] = head->sprite.position.z;
        values[3] = head->optionG0;
        values[4] = head->optionG1;
        values[5] = head->optionG2;
        values[6] = head->previousHit;
        values[7] = (s32)head->parent;
        args.count = 8;
        args.values = values;
        Script_Call(head->optionD, &args);
    }
    Bestiary_UnlockEntry(31);
    if (head->previousHit & 1) {
        Player_AddExperience(head->optionA);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(head->bodyReactionFlags, &gGameState->defeats.muspellHead);
    }
}
