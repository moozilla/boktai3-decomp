#include "system/game_state/enemy_defeats.h"
#include "monsters/cannons/wind_cannon.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void CombatActor_RecordDefeat(struct FanCannon *p)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    if (p->f13c) {
        values[0] = p->sprite.position.x;
        values[1] = p->sprite.position.y;
        values[2] = p->sprite.position.z;
        values[3] = p->f160;
        values[4] = p->f164;
        values[5] = p->f168;
        values[6] = p->f158;
        values[7] = p->name;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(p->f13c, &arguments);
    }
    Bestiary_UnlockEntry(34);
    if (p->f158 & 1) {
        Player_AddExperience(p->f130);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(p->bodyReactionFlags, &gGameState->defeats.windCannon);
    }
}
