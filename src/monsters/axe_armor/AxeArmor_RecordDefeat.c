#include "system/game_state/enemy_defeats.h"
#include "monsters/axe_armor/axe_armor.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void AxeArmor_RecordDefeat(struct AxeArmor *p)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    if (p->valueD) {
        values[0] = p->sprite.position.x;
        values[1] = p->sprite.position.y;
        values[2] = p->sprite.position.z;
        values[3] = p->valueG0;
        values[4] = p->valueG1;
        values[5] = p->valueG2;
        values[6] = p->displayedDamageType;
        values[7] = (s32)p->parent;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(p->valueD, &arguments);
    }
    Bestiary_UnlockEntry(29);
    if (p->displayedDamageType & 1) {
        Player_AddExperience(p->unknown148);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(p->bodyReactionFlags, &gGameState->defeats.axeArmor);
    }
}
