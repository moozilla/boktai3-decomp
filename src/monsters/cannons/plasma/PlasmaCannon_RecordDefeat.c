#include "system/game_state/enemy_defeats.h"
#include "script/script_utility.h"
#include "monsters/cannons/plasma_cannon.h"
#include "global.h"
void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void PlasmaCannon_RecordDefeat(struct OrangeSpineActor *p)
{
    s32 values[8];
    struct ScriptUtilityArguments m;
    if (p->unknown168) {
        values[0] = p->sprite.coordinates.position.x;
        values[1] = p->sprite.coordinates.position.y;
        values[2] = p->sprite.coordinates.position.z;
        values[3] = p->unknown158;
        values[4] = p->unknown15C;
        values[5] = p->unknown160;
        values[6] = p->reactionFlags;
        values[7] = (s32)p->hud;
        m.count = 8;
        m.values = values;
        Script_Call(p->unknown168, &m);
    }
    Bestiary_UnlockEntry(36);
    if (p->reactionFlags & 1) {
        Player_AddExperience(p->unknown144);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(p->bodyReactionFlags, &gGameState->defeats.plasmaCannon);
    }
}
