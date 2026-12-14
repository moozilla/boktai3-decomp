#include "npc/story_character/scene_character.h"
#include "scene/motion/scene_facing.h"
#include "engine/engine.h"
#include "scene/collision/packed_contact_vector.h"
static inline void setHandler(void (*fn)(void), void (**slot)(void))
{
    *slot = fn;
}

void SceneMessages_RegisterReceiver(void *, void *, s32);
void StoryCharacter_EnterPendingState(void);
void StoryCharacter_OnUpdateDisplay(void);
void StoryCharacter_OnCommand(void);
void StoryCharacter_OnUpdateState(void);
void StoryCharacter_OnRender(void);
void StoryCharacter_OnUnregisterReceiver(void);
void Actor_OnHiddenIdleUpdate(void);
void Actor_UpdateTargetFacing(void);

// confidence=low: creates a state actor from script keywords (k variant, p position, d angle, b, i behavior).
s32 StoryCharacter_CreateFromScriptEntry(void *manager, void *name)
{
    s32 model;
    s32 fail;
    s32 variant;
    s32 angle;
    struct SceneActor *npc;
    struct PackedContactVector position;
    variant = Script_GetKeywordValue('k', 0);
    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    angle = Script_GetKeywordValue('d', 0);
    model = 0xE02E;
    fail = -1;
    npc = Actor_Allocate(name, variant);
    if (!npc)
        return -1;
    if (Actor_InitMotion(npc, name, &position, angle) < 0)
        return -1;
    if (Actor_InitDrawable(npc, 2, 0xE02E, 0, 0) < 0)
        return fail;
    Actor_InitShadow(npc, (u32)npc->drawable.common.position, 1, 0, 0x40);
    SceneMessages_RegisterReceiver(&npc->receiver.queue, name, 5);
    npc->body.direction = angle;
    npc->facing8 = SceneFacing_EightWay(angle);
    npc->facing4 = SceneFacing_FourWay(angle);
    setHandler(StoryCharacter_EnterPendingState, (void (**)(void))&npc->query);
    setHandler(StoryCharacter_OnUpdateDisplay, (void (**)(void))&npc->callbacks[0]);
    setHandler(StoryCharacter_OnCommand, (void (**)(void))&npc->callbacks[1]);
    setHandler(StoryCharacter_OnUpdateState, (void (**)(void))&npc->callbacks[2]);
    setHandler(StoryCharacter_OnRender, (void (**)(void))&npc->callbacks[3]);
    setHandler(StoryCharacter_OnUnregisterReceiver, (void (**)(void))&npc->destroy);
    if (Script_SeekToKeyword('b')) {
        npc->modeA = Script_GetValue();
        npc->modeB = Script_GetValue();
        npc->modeValue = Script_GetValue();
    } else {
        npc->modeA = 0;
        npc->modeB = 1;
        npc->modeValue = 0;
    }

    Actor_InitResources(manager, npc, model, 0);
    Actor_LinkToManager(manager, npc);
    switch (Script_GetKeywordValue('i', 0)) {
        case 0:
            npc->targetInterruptRange = 0x400;
            npc->targetProximityRange = 0x1000;
            SceneCharacter_SetCommandState(npc, 0xA);
            SceneCharacter_StartMotion(npc, Actor_UpdateTargetFacing, 0xA);
            break;
        case 1:
            SceneCharacter_SetCommandState(npc, 0);
            SceneCharacter_StartMotion(npc, Actor_OnHiddenIdleUpdate, 1);
            break;
    }
}
