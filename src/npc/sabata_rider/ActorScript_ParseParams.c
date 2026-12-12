#include "scene/actor/actor_script_position.h"
#include "npc/sabata_rider/sabata_rider.h"

void ActorScript_ParseParams(struct RegistryActor *actor)
{
    struct ScenePoolVec32 position;
    actor->control.owner = (void *)Script_GetKeywordValue('n', 0);
    if (Script_SeekToKeyword('P')) {
        s32 a, b, c, d;
        a = Script_GetPc() ? Script_GetValue() + 12 : 12;
        b = Script_GetPc() ? Script_GetValue() + 18 : 18;
        c = Script_GetPc() ? Script_GetValue() + 6 : 6;
        d = Script_GetPc() ? Script_GetValue() : 0;
        actor->stats.state48[3] = Script_GetPc() ? Script_GetValue() : 0;
        actor->stats.state48[0] = a;
        actor->stats.state48[2] = b;
        actor->stats.state48[1] = c;
        actor->stats.state48[4] = d;
    }
    if (Script_SeekToKeyword('s')) {
        s32 health, amount;
        health = Script_GetPc() ? Script_GetValue() : 1000;
        amount = Script_GetPc() ? Script_GetValue() : 100;
        actor->stats.value = health;
        actor->stats.limit = health;
        actor->stats.amount = amount;
    }
    if (Script_SeekToKeyword('p')) {
        const struct ParticipantActor *player;

        position.x = Script_GetPc() ? Script_GetValue() : 0;
        position.y = Script_GetPc() ? Script_GetValue() : 0;
        position.z = Script_GetPc() ? Script_GetValue() : 0;
        player = (const struct ParticipantActor *)gParticipantActors[0];
        ActorStats_SetScriptPosition(&actor->stats, &position, &player->stats);
    }
}
