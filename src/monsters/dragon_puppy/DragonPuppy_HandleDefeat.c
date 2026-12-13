#include "system/game_state/enemy_defeats.h"
#include "script/script_utility.h"
#include "monsters/dragon_puppy.h"
#include "global.h"
void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void DragonPuppy_HandleDefeat(struct DragonPuppy *p)
{
    s32 values[8];
    struct ScriptUtilityArguments m;
    if (p->unknown168) {
        values[0] = p->sprite.position.x;
        values[1] = p->sprite.position.y;
        values[2] = p->sprite.position.z;
        values[3] = p->unknown158;
        values[4] = p->unknown15C;
        values[5] = p->unknown160;
        values[6] = p->stateWord;
        values[7] = (s32)p->context;
        m.count = 8;
        m.values = values;
        Script_Call(p->unknown168, &m);
    }
    Bestiary_UnlockEntry(3);
    if (p->stateWord & 1) {
        Player_AddExperience(p->unknown144);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(p->bodyReactionFlags, &gGameState->defeats.dragonPuppy);
    }
}
