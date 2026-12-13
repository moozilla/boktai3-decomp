#include "system/game_state/enemy_defeats.h"
#include "monsters/garmr_statue.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void GarmrStatue_HandleDefeat(struct GarmrStatue *p)
{
    s32 values[8];
    struct ScriptUtilityArguments arguments;
    if (p->unknown160) {
        values[0] = p->sprite.display.position.x;
        values[1] = p->sprite.display.position.y;
        values[2] = p->sprite.display.position.z;
        values[3] = p->unknown154;
        values[4] = p->unknown158;
        values[5] = p->unknown15C;
        values[6] = p->reactionFlags;
        values[7] = (s32)p->hud;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(p->unknown160, &arguments);
    }
    Bestiary_UnlockEntry(30);
    if (p->reactionFlags & 1) {
        Player_AddExperience(p->unknown140);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(p->bodyReactionFlags, &gGameState->defeats.garmrStatue);
    }
}
