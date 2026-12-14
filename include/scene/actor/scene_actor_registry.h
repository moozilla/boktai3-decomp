#ifndef GUARD_SCENE_ACTOR_REGISTRY_H
#define GUARD_SCENE_ACTOR_REGISTRY_H
#include "engine/engine.h"
#include "scene/collision/contact_actor.h"
#include "monsters/chase_actor.h"
#include "npc/manager/scene_actor_animation.h"
/* Tentative actor-registry manager. Narrow views cover only reviewed fields. */
/* Embedded control block beginning at actor +0x3D4. */
struct SceneActorRegistryCallbackBlock {
    u8 unknown0[0x70];
    void *fallback;
};
/*
 * Padded views of the room actor drawable: drawableKind 0 is a struct
 * SceneActorAnimationSequenceDrawable, otherwise a struct SceneActorAnimationTileDrawable
 * (npc/manager/scene_actor_animation.h). src/scene uses those; some monster units still
 * read through these two views (flags = sprite.flags / tile.flags, state2C = tile.elapsed,
 * parameter34 = tile.frameIndex, animation = the sequence drawable's graphics).
 */
struct SceneActorRegistrySequenceDrawable {
    u32 flags;
    u8 unknown4[0x18];
    struct ContactPosition position;
    u8 unknown24[8], animation[6];
    u16 paletteBank;
};
struct SceneActorRegistryTileDrawable {
    u8 unknown0[0x28];
    u32 flags;
    u16 state2C;
    u8 unknown2E[6];
    u16 parameter34;
    u8 unknown36[0xA];
    struct ContactPosition position;
    u8 unknown48[0x12];
    u16 paletteBank;
    u8 unknown5C[0xC];
    u8 *palette;
};
union SceneActorRegistryPackedPosition {
    struct ContactPosition position;
    struct {
        u32 x : 16, y : 16, z : 16, padding : 16;
    } packed;
};
struct SceneActorRegistryNode {
    struct SceneActorRegistryNode *next;
    struct ChaseActor *actor;
};
struct SceneActorRegistryMessage {
    u16 receiverId, unknown2;
    u8 *data;
};
/* A registry message's bytes: who receives them, then what they receive. */
struct SceneActorDelivery {
    u16 target; /* 1 everyone, 2 a category, 3 one actor */
    u8 category, unknown3;
    union {
        u8 data[4];
        struct {
            u16 id;
            u8 data[2];
        } actor;
    } payload;
};
/* Registry categories 10 and 23 have independent 32-step RGB15 transitions. */
struct SceneActorPaletteTransition {
    u16 colors[16];
    u16 remaining, destinationBank;
    s16 red[16], green[16], blue[16];
    s8 deltaRed[16], deltaGreen[16], deltaBlue[16];
};
/* Palette transition bits of SceneActorRegistryManager.flags (provisional names). */
#define REGISTRY_PALETTE_ACTIVE         0x2000
#define REGISTRY_PALETTE_ADVANCED_MIMIC 0x4000 /* stepped this frame */
#define REGISTRY_PALETTE_ADVANCED_GHOST 0x8000 /* stepped this frame */
#define REGISTRY_PALETTE_AUXILIARY      0x20000
struct SceneActorRegistryManager {
    struct Task task;
    struct SceneActorRegistryMessage *messages;
    struct SceneActorRegistryNode *sentinel, *cursor;
    u32 resourceId;
    u16 unknown28, frame;
    u32 flags;
    u8 mode, unknown31;
    u16 linkedCount; /* actors linked now; SceneActorRegistry_LinkActor refuses a 21st */
    struct Task *controlTask, *variantTask, *attachmentTask;
    u8 unknown40[0x10];
    struct Task *category14Task;
    u16 controlTaskId, variantTaskId, attachmentTaskId;
    u8 unknown5A[6];
    u16 category14TaskId;
    u16 totalLinks; /* links since the manager started (never decremented) */
    struct SceneActorPaletteTransition category10, category23;
    u8 unknown1CC[0xB4];
    u32 subsystem[2];
};
/* 0x020004A8 */
extern struct SceneActorRegistryManager *gSceneActorRegistryManager;
/* 0x020004AC */
extern struct SceneActorRegistryNode *gSceneActorRegistryNode;
void SceneActorRegistry_UpdateActors(struct SceneActorRegistryManager *);
void SceneActorRegistry_DestroyActors(void);
void SceneActorRegistry_AdvanceInactiveActors(struct SceneActorRegistryManager *);
void SceneActorRegistry_ResetRouteAndColliders(struct ChaseActor *);
void SceneActorRegistry_ResetRoute(struct ChaseActor *);
void SceneActorRegistry_RestoreActorDefaults(struct ChaseActor *);
void SceneActorRegistry_UpdateBackgroundFlag(struct SceneActorRegistryManager *);
s32 SceneActorRegistry_TickManager(struct SceneActorRegistryManager *);
s32 SceneActorRegistry_DestroyManager(struct SceneActorRegistryManager *);
s32 SceneActorRegistry_InitializeManager(struct SceneActorRegistryManager *, u32, u32);
struct SceneActorRegistryManager *SceneActorRegistry_CreateManager(u32, u32);
void SceneActorRegistry_ResetManager(void);
#endif
