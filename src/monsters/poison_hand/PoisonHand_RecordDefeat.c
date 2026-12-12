#include "system/game_state/enemy_defeats.h"
#include "global.h"
#include "engine/engine.h"
#include "monsters/poison_hand.h"
#include "script/script_utility.h"

void Bestiary_UnlockEntry(s32);
void Player_AddExperience(s32);

void PoisonHand_RecordDefeat(struct PoisonHand *hand)
{
    s32 values[8];
    struct ScriptUtilityArguments args;

    if (hand->unknown164) {
        values[0] = hand->sprite.position.x;
        values[1] = hand->sprite.position.y;
        values[2] = hand->sprite.position.z;
        values[3] = hand->unknown158;
        values[4] = hand->unknown15C;
        values[5] = hand->unknown160;
        values[6] = hand->reaction;
        values[7] = (s32)hand->hud;
        args.count = 8;
        args.values = values;
        Script_Call(hand->unknown164, &args);
    }
    Bestiary_UnlockEntry(32);
    if (hand->reaction & 1) {
        Player_AddExperience(hand->unknown148);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(hand->bodyReactionFlags, &gGameState->defeats.poisonHand);
    }
}
