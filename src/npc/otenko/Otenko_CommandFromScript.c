#include "npc/otenko/otenko_actor.h"
#include "engine/engine.h"
#include "player/player.h"
#include "engine/ram.h"
#include "scene/motion/scene_facing.h"
struct OtenkoActor *Actor_FindById(void *manager, s32 name);
s32 Math_Atan2(s32 dx, s32 dz);
void Otenko_UpdateScriptedAnimation4(void);
/* Set the motion angle and its directional animation rows. */
static inline void setAngle(struct OtenkoActor *npc, s32 angle)
{
    npc->body.direction = angle;
    npc->facing8 = SceneFacing_EightWay(angle);
    npc->facing4 = SceneFacing_FourWay(angle);
    npc->targetAngle = npc->body.direction;
}
/* Registry routine 8918: puts scene NPC -n (default: the last one created,
   gSceneNpc) into the scripted state (mode 0x10, state 14, update
   Otenko_UpdateScriptedAnimation4), then -p x y z, -d angle, -w face the player, -s sets flag 1. */
void Otenko_CommandFromScript(void)
{
    struct OtenkoActor *npc;
    u8 mode;
    void (*update)(void);
    if (!gSceneNpc)
        return;
    if (Script_SeekToKeyword('n')) {
        if (!gSceneActorListManager)
            return;
        npc = Actor_FindById(gSceneActorListManager, Script_GetKeywordValue('n', 0));
        if (!npc)
            return;
    } else
        npc = (struct OtenkoActor *)gSceneNpc;
    mode = 0x10;
    npc->stage = 0;
    npc->stageEntered = 0;
    npc->state = mode;
    npc->timer = 0;
    npc->commandEntered = 1;
    update = Otenko_UpdateScriptedAnimation4;
    npc->prevState = 14;
    npc->stateCallback = update;
    npc->stateFrame = 0;
    npc->animationEntered = 1;
    npc->animationPhase = 0;
    if (Script_SeekToKeyword('p')) {
        npc->body.position.x = Script_GetValue();
        npc->body.position.y = Script_GetValue();
        npc->body.position.z = Script_GetValue();
    }
    if (Script_SeekToKeyword('d'))
        setAngle(npc, Script_GetValue());
    if (Script_GetKeywordValue('w', 0) > 0) {
        struct Player *player = gPlayers[0];
        s16 *pos = &npc->body.position.x;
        setAngle(npc,
                 Math_Atan2(player->body.position.x - pos[0], player->body.position.z - pos[2]));
    }
    if (Script_GetKeywordValue('s', 0) > 0)
        npc->commandFlags |= 1;
}
