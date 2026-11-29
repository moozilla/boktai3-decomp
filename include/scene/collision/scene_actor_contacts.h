#ifndef GUARD_SCENE_ACTOR_CONTACTS_H
#define GUARD_SCENE_ACTOR_CONTACTS_H
#include "scene/actor/scene_actor_registry.h"
#include "engine/task.h"
/* Tentative contact-candidate list shared with the preceding 08072264 cohort. */
struct SceneActorContactNode {
    void *object;
    u8 flags, kind;
    u16 cooldown;
    struct ChaseActor *owner;
    struct SceneActorContactNode *next;
};
struct SceneActorContactManager {
    struct Task task;
    u32 field18;
    s32 count;
    u32 frame;
    u16 resourceId, unknown26;
    struct SceneActorContactNode *head;
};
/* 0x020001A0 */
extern struct SceneActorContactManager *gSceneActorContactManager;
void SceneActorScript_DispatchKindPayload(void *);
s32 SceneActorContacts_ResetList(void); /* void; SetOwner returns its r0 */
u8 SceneActorContacts_CanSelectNode(struct SceneActorContactNode *);
void SceneActorContacts_ReleaseInvalidOwners(void);
u8 SceneActorContacts_EvaluateCandidate(struct SceneActorContactNode *, struct ChaseActor *, s32 *);
struct SceneActorContactNode *SceneActorContacts_SelectForActor(struct ChaseActor *, u32);
void SceneActorContacts_TickCooldowns(void);
u32 SceneActorContacts_Update(struct SceneActorContactManager *);
struct SceneActorContactManager *SceneActorContacts_Destroy(struct SceneActorContactManager *);
s32 SceneActorContacts_SetOwner(struct SceneActorContactManager *, u16);
void SceneActorContacts_Reset(void);
#endif
