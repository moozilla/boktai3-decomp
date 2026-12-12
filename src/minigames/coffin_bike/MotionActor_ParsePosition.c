#include "scene/actor/actor_script_position.h"

void MotionActor_ParsePosition(void *actor)
{
    struct ParticipantActor *participant = actor;
    struct ScenePoolVec32 position;

    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetPc() ? Script_GetValue() : 0;
        position.y = Script_GetPc() ? Script_GetValue() : 0;
        position.z = Script_GetPc() ? Script_GetValue() : 0;
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    ActorStats_SetScriptPosition(&participant->stats, &position, NULL);
    participant->stats.movementOffset = Script_GetKeywordValue('l', 0x20) << 12;
}
