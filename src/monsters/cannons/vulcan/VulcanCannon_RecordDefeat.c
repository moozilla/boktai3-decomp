#include "system/game_state/enemy_defeats.h"
#include "monsters/cannons/vulcan_cannon_worker.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void VulcanCannon_RecordDefeat(struct VulcanCannon *p)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    if (p->deathScript) {
        values[0] = p->display.position.x;
        values[1] = p->display.position.y;
        values[2] = p->display.position.z;
        values[3] = p->args[0];
        values[4] = p->args[1];
        values[5] = p->args[2];
        values[6] = p->hitFlags;
        values[7] = (s32)p->owner;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(p->deathScript, &arguments);
    }
    Bestiary_UnlockEntry(35);
    if (p->hitFlags & 1) {
        Player_AddExperience(p->defeatId);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(p->bodyReactionFlags, &gGameState->defeats.vulcanCannon);
    }
}
