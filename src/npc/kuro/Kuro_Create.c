#include "npc/story_character/scene_character.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/task_manager.h"
#include "scene/collision/packed_contact_vector.h"
#include "scene/motion/scene_facing.h"

/* Kuro uses the start of the character effects area for its own animation state: an
 * animation group (0 or 1) that offsets its animation entries, an attachment and a
 * palette blend countdown. */
struct KuroState {
    u16 tag;
    u8 unknown2[0x14];
    u16 field16;
    void *attachment;
    s32 paletteBlendFrames;
};

struct SceneNpc *Actor_Allocate(s32 name, s32 variant);
s32 Actor_InitMotion(struct SceneNpc *, s32 name, struct PackedContactVector *, s32 angle);
s32 Actor_InitDrawable(struct SceneNpc *, s32 kind, s32 a, s32 b, s32 c);
void Actor_InitShadow(struct SceneNpc *, u32, s32, s32, s32);
void SceneMessages_RegisterReceiver(void *, s32, s32);
void Actor_InitResources(void *, struct SceneNpc *, s32, s32);
void Actor_LinkToManager(void *, struct SceneNpc *);
void Actor_InitBehaviorFromScript(void *, struct SceneNpc *);
void DisplayAnimation_SetFlags(void *, u32);
void Actor_DisableShadow(struct SceneNpc *);
void Actor_OnIdleUpdate(void);
void Actor_OnHiddenIdleUpdate(void);
void Actor_OnConfiguredAnimationUpdate(void);
void Kuro_EnterRequestedState(void);
void Kuro_OnFrameUpdate(void);
void Kuro_OnBehaviorUpdate(void);
void Kuro_TickStateAndPalette(void);
void Kuro_OnVisibilityUpdate(void);
void Kuro_DispatchReceiverCallback(void);
void Kuro_EnterIdleFacing(void);
void Kuro_UpdateState17AnimationA(void);
u8 SceneCharacter_GetPathNodeState(struct SceneNpc *);

/* Creates a scene NPC (model E00E) named -n, variant -k (default 2), at -p
   facing -d, keeping tag (0 or 1, from its two registry callers) at +0x20;
   behavior -i (0, 1, 2, 4, 8) as in Otenko_CreateFromScript. */
void Kuro_Create(u32 tag)
{
    struct KuroState *state;
    struct SceneActorBody *body;
    s32 height;
    // The model id as one local for both calls; with the literal in each call
    // agbcc kept it in sb (found by tools/translate.py).
    s32 model = 0xE00E;
    void *manager = gSceneActorListManager;
    s32 name;
    s32 variant;
    s32 angle;
    struct SceneNpc *npc;
    struct PackedContactVector position;
    u32 zero;
    if (!manager)
        return;
    name = Script_GetKeywordValue('n', 0);
    variant = Script_GetKeywordValue('k', 2);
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
    zero = 0;
    npc = Actor_Allocate(name, variant);
    if (!npc)
        return;
    if (Actor_InitMotion(npc, name, &position, angle) < 0)
        return;
    if (Actor_InitDrawable(npc, 2, model, 0, 0) < 0)
        return;
    state = (struct KuroState *)&npc->effects;
    state->tag = tag;
    state->field16 = 0;
    state->attachment = NULL;
    state->paletteBlendFrames = 0;
    body = &npc->body;
    height = SCENE_NPC_SHORT_MOTION_OFFSET;
    body->positionOffset.x = 0;
    body->positionOffset.y = height;
    body->positionOffset.z = zero;
    Actor_InitShadow(npc, (u32)npc->display.position, 1, 0, 0x40);
    SceneMessages_RegisterReceiver(&npc->receiver, name, 5);
    npc->body.direction = angle;
    npc->facing8 = SceneFacing_EightWay(angle);
    npc->facing4 = SceneFacing_FourWay(angle);
    Task_SetManager(Kuro_EnterRequestedState, &npc->callbacks[5]);
    Task_SetManager(Kuro_OnFrameUpdate, &npc->callbacks[0]);
    Task_SetManager(Kuro_OnBehaviorUpdate, &npc->callbacks[1]);
    Task_SetManager(Kuro_TickStateAndPalette, &npc->callbacks[2]);
    Task_SetManager(Kuro_OnVisibilityUpdate, &npc->callbacks[3]);
    Task_SetManager(Kuro_DispatchReceiverCallback, &npc->callbacks[4]);
    npc->targetAngle = angle;
    Actor_InitResources(manager, npc, model, 0);
    Actor_LinkToManager(manager, npc);
    Actor_InitBehaviorFromScript(manager, npc);
    switch (Script_GetKeywordValue('i', 0)) {
        case 0:
            SceneNpc_SetCommandState(npc, 1);
            SceneNpc_EnterUpdate(npc, Kuro_EnterIdleFacing, 2);
            break;
        case 1:
            SceneNpc_SetCommandState(npc, 0);
            SceneNpc_EnterUpdate(npc, Actor_OnHiddenIdleUpdate, 1);
            DisplayAnimation_SetFlags(&npc->display, 1);
            Actor_DisableShadow(npc);
            break;
        case 2:
            npc->controlled = 1;
            if (npc->routeId >= 0) {
                SceneNpc_SetCommandState(npc, SceneCharacter_GetPathNodeState(npc));
                SceneNpc_EnterUpdate(npc, Actor_OnIdleUpdate, 2);
            } else {
                SceneNpc_SetCommandState(npc, 6);
                SceneNpc_EnterUpdate(npc, Actor_OnConfiguredAnimationUpdate, 7);
            }
            break;
        case 8:
            SceneNpc_SetCommandState(npc, 0x15);
            SceneNpc_EnterUpdate(npc, Kuro_UpdateState17AnimationA, 0x12);
            break;
        case 4:
            SceneNpc_SetCommandState(npc, 6);
            SceneNpc_EnterUpdate(npc, Actor_OnConfiguredAnimationUpdate, 7);
            break;
    }
}
