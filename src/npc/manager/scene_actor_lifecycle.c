#include "npc/manager/scene_actor_allocation.h"

static struct SceneActorAnimationEntry sSceneActorAnimationsDE23[] = {
    {4, 1, 0},
    {4, 1, 5},
    {4, 1, 0},
    {4, 1, 5},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDE23_1[] = {
    {4, 1, 244},
    {4, 1, 249},
    {4, 1, 244},
    {4, 1, 249},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsD495[] = {
    {4, 1, 0},
    {4, 1, 1},
    {4, 1, 0},
    {4, 1, 1},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsAE52[] = {
    {3, 1, 0},
    {3, 1, 6},
    {3, 1, 24},
    {3, 1, 6},
};

static struct SceneActorAnimationEntry sSceneActorAnimations9247[] = {
    {3, 0, 7},
    {3, 0, 8},
    {3, 0, 9},
    {3, 0, 8},
};

static struct SceneActorAnimationEntry sSceneActorAnimations97D3[] = {
    {4, 0, 0},  {4, 0, 0},  {4, 0, 0},  {4, 0, 22}, {0, 0, 1},  {0, 0, 10}, {0, 0, 3},  {0, 0, 19},
    {0, 0, 23}, {3, 0, 14}, {3, 0, 15}, {3, 0, 16}, {3, 0, 20}, {3, 0, 17}, {0, 0, 11},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDFCE[] = {
    {4, 1, 0},  {3, 1, 5},  {4, 1, 0},  {3, 1, 7},  {1, 0, 9},  {1, 0, 10},
    {1, 0, 11}, {1, 0, 12}, {1, 0, 13}, {1, 0, 14}, {1, 0, 15},
};

static struct SceneActorAnimationEntry sSceneActorAnimations1778[] = {
    {4, 1, 0},
    {3, 1, 5},
    {4, 1, 0},
    {3, 1, 5},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDFDE[] = {
    {4, 1, 0},  {3, 1, 5},  {4, 1, 0},  {3, 1, 5},  {3, 2, 7},  {3, 2, 11},
    {3, 2, 12}, {1, 1, 15}, {3, 3, 17}, {3, 3, 18}, {3, 3, 19},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDFEE[] = {
    {4, 1, 0}, {3, 1, 5}, {4, 1, 0}, {3, 1, 5},  {3, 2, 10}, {1, 0, 14},
    {0, 1, 7}, {0, 1, 8}, {0, 1, 9}, {0, 1, 17}, {0, 1, 16},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDFFE[] = {
    {4, 1, 0}, {3, 1, 5}, {4, 1, 0}, {3, 1, 5}, {1, 1, 7}, {1, 1, 8}, {1, 1, 10}, {1, 1, 9},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE00E[] = {
    {4, 1, 0},  {3, 1, 5},  {1, 1, 9},  {3, 1, 7},  {1, 1, 10}, {1, 1, 11}, {1, 1, 12},
    {1, 1, 13}, {1, 1, 14}, {1, 1, 15}, {4, 1, 16}, {3, 1, 21}, {1, 1, 25}, {3, 1, 23},
    {1, 1, 26}, {1, 1, 27}, {1, 1, 28}, {1, 1, 29}, {1, 1, 30}, {1, 1, 31}, {0, 1, 32},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE01E[] = {
    {4, 1, 0},
    {3, 1, 5},
    {4, 1, 0},
    {3, 1, 7},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE02E[] = {
    {4, 1, 0},
    {3, 1, 5},
    {4, 1, 0},
    {3, 1, 7},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE03E[] = {
    {4, 1, 0},
    {4, 1, 0},
    {4, 1, 0},
    {4, 1, 0},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE04E[] = {
    {4, 1, 0},
    {3, 1, 5},
    {4, 1, 0},
    {3, 1, 6},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDFCE_1[] = {
    {4, 1, 16},
    {3, 1, 21},
    {4, 1, 16},
    {3, 1, 23},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE03E_1[] = {
    {4, 1, 5},
    {3, 1, 10},
    {4, 1, 5},
    {3, 1, 12},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE04E_1[] = {
    {4, 1, 7},
    {3, 1, 12},
    {4, 1, 7},
    {3, 1, 14},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE2DE[] = {
    {4, 1, 4}, {4, 1, 4}, {4, 1, 4}, {4, 1, 4}, {2, 1, 9}, {2, 1, 11}, {2, 1, 13},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE2DE_1[] = {
    {2, 1, 0}, {2, 1, 0}, {2, 1, 0}, {2, 1, 0}, {2, 1, 2},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE2EE[] = {
    {2, 1, 0},
    {2, 1, 0},
    {2, 1, 0},
    {2, 1, 0},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE2EE_1[] = {
    {2, 1, 2},
    {2, 1, 2},
    {2, 1, 2},
    {2, 1, 2},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE2EE_2[] = {
    {2, 1, 4},
    {2, 1, 4},
    {2, 1, 4},
    {2, 1, 4},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE2FE[] = {
    {4, 1, 0},
    {3, 1, 5},
    {4, 1, 0},
    {3, 1, 5},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDFCE_2[] = {
    {2, 1, 25},
    {2, 1, 25},
    {2, 1, 25},
    {2, 1, 27},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDFFE_1[] = {
    {2, 1, 11}, {2, 1, 11}, {2, 1, 11}, {2, 1, 13}, {1, 0, 14},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsE03E_2[] = {
    {2, 1, 14},
    {2, 1, 14},
    {2, 1, 14},
    {2, 1, 14},
};

static struct SceneActorAnimationEntry sSceneActorAnimations35E3[] = {
    {4, 1, 0},  {3, 1, 5},  {4, 1, 0},  {3, 1, 5},  {3, 2, 7},  {3, 2, 8},  {3, 3, 11},
    {3, 3, 12}, {3, 3, 13}, {3, 1, 17}, {3, 3, 19}, {3, 3, 20}, {3, 3, 21}, {3, 3, 25},
    {3, 3, 26}, {3, 3, 27}, {3, 2, 31}, {3, 2, 32}, {3, 3, 35}, {3, 3, 36}, {3, 3, 37},
    {3, 1, 41}, {1, 0, 43}, {0, 0, 54}, {0, 0, 55}, {0, 0, 56}, {0, 0, 57},
};

static struct SceneActorAnimationEntry sSceneActorAnimations35E3_1[] = {
    {3, 5, 44}, {3, 5, 44}, {3, 5, 44}, {3, 5, 44}, {3, 5, 45}, {3, 5, 46}, {3, 5, 47}, {3, 5, 48},
};

static struct SceneActorAnimationEntry sSceneActorAnimationsDE23_2[] = {
    {4, 1, 244}, {4, 1, 249}, {4, 1, 244}, {4, 1, 249}, {0, 0, 472}, {0, 0, 471}, {4, 1, 466},
    {3, 1, 454}, {0, 0, 471}, {0, 0, 472}, {0, 0, 449}, {4, 1, 456}, {4, 1, 461}, {4, 1, 323},
};

static struct SceneActorAnimationEntry sSceneActorAnimations2499[] = {
    {4, 0, 5},
    {4, 0, 36},
    {4, 0, 5},
    {4, 0, 36},
};

static struct SceneActorResourceEntry sSceneActorResourceTable[] = {
    {0xDE23, 0, 0, {sSceneActorAnimationsDE23}},   {0xD495, 0, 0, {sSceneActorAnimationsD495}},
    {0xAE52, 0, 0, {sSceneActorAnimationsAE52}},   {0x9247, 0, 0, {sSceneActorAnimations9247}},
    {0x97D3, 0, 0, {sSceneActorAnimations97D3}},   {0xDFCE, 0, 0, {sSceneActorAnimationsDFCE}},
    {0x1778, 0, 0, {sSceneActorAnimations1778}},   {0xDFDE, 0, 0, {sSceneActorAnimationsDFDE}},
    {0xDFEE, 0, 0, {sSceneActorAnimationsDFEE}},   {0xDFFE, 0, 0, {sSceneActorAnimationsDFFE}},
    {0xE00E, 0, 0, {sSceneActorAnimationsE00E}},   {0xE01E, 0, 0, {sSceneActorAnimationsE01E}},
    {0xE02E, 0, 0, {sSceneActorAnimationsE02E}},   {0xE03E, 0, 0, {sSceneActorAnimationsE03E}},
    {0xE04E, 0, 0, {sSceneActorAnimationsE04E}},   {0xDE23, 1, 0, {sSceneActorAnimationsDE23_1}},
    {0xDFCE, 1, 0, {sSceneActorAnimationsDFCE_1}}, {0xE03E, 1, 0, {sSceneActorAnimationsE03E_1}},
    {0xE04E, 1, 0, {sSceneActorAnimationsE04E_1}}, {0xE2DE, 0, 0, {sSceneActorAnimationsE2DE}},
    {0xE2DE, 1, 0, {sSceneActorAnimationsE2DE_1}}, {0xE2EE, 0, 0, {sSceneActorAnimationsE2EE}},
    {0xE2EE, 1, 0, {sSceneActorAnimationsE2EE_1}}, {0xE2EE, 2, 0, {sSceneActorAnimationsE2EE_2}},
    {0xE2FE, 0, 0, {sSceneActorAnimationsE2FE}},   {0xDFCE, 2, 0, {sSceneActorAnimationsDFCE_2}},
    {0xDFFE, 1, 0, {sSceneActorAnimationsDFFE_1}}, {0xE03E, 2, 0, {sSceneActorAnimationsE03E_2}},
    {0x35E3, 0, 0, {sSceneActorAnimations35E3}},   {0x35E3, 1, 0, {sSceneActorAnimations35E3_1}},
    {0xDE23, 2, 0, {sSceneActorAnimationsDE23_2}}, {0x2499, 0, 0, {sSceneActorAnimations2499}},
};

static struct SceneActorResourceEntry sSceneActorResourceTableAlt[] = {
    {0xDE23, 0, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xD495, 0, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xAE52, 0, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0x9247, 0, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0x97D3, 0, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xDFCE, 0, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0x1778, 0, 0, {.footstepFrames = {4, 0, 4, 0}}},
    {0xDFDE, 0, 1, {.footstepFrames = {2, 0, 2, 0}}},
    {0xDFEE, 0, 1, {.footstepFrames = {2, 0, 2, 0}}},
    {0xDFFE, 0, 2, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE00E, 0, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xE01E, 0, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE02E, 0, 1, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE03E, 0, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xE04E, 0, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xDE23, 1, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xDFCE, 1, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE03E, 1, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE04E, 1, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE2DE, 0, 1, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xE2DE, 1, 1, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE2EE, 0, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE2EE, 1, 1, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE2EE, 2, 1, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE2FE, 0, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0xDFCE, 2, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0xDFFE, 1, 2, {.footstepFrames = {2, 0, 2, 0}}},
    {0xE03E, 2, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0x35E3, 0, 0, {.footstepFrames = {4, 0, 4, 0}}},
    {0x35E3, 1, 0, {.footstepFrames = {-1, -1, -1, -1}}},
    {0xDE23, 2, 0, {.footstepFrames = {2, 0, 2, 0}}},
    {0x2499, 0, 0, {.footstepFrames = {2, 0, 2, 0}}},
};

void *Actor_FindResourceData(int type, int variant)
{
    int i = 0;
    const struct SceneActorResourceEntry *entry = sSceneActorResourceTable;
    for (; i < 32; entry++, i++)
        if (entry->type == type && entry->variant == variant)
            return entry->payload.data;
    return 0;
}

const struct SceneActorResourceEntry *Actor_FindResourceEntry(int type, int variant)
{
    int i;
    for (i = 0; i < 32; i++) {
        const struct SceneActorResourceEntry *entry = &sSceneActorResourceTableAlt[i];
        if (entry->type == type && entry->variant == variant)
            return entry;
    }
    return 0;
}

int Actor_InitResources(void *unused, struct SceneActor *actor, int type, int variant)
{
    actor->animationEntries = Actor_FindResourceData(type, variant);
    if (actor->animationEntries) {
        actor->resourceEntry = Actor_FindResourceEntry(type, variant);
        if (actor->resourceEntry)
            return 0;
    }
    return -1;
}

void Actor_LinkToManager(struct SceneActorManager *manager, struct SceneActor *actor)
{
    if (manager->head)
        manager->head->next = actor;
    actor->next = 0;
    actor->previous = manager->head;
    manager->head = actor;
    actor->active = 1;
}

void Actor_UnlinkFromManager(struct SceneActorManager *manager, struct SceneActor *actor)
{
    if (actor->next)
        actor->next->previous = actor->previous;
    else
        manager->head = actor->previous;
    if (actor->previous)
        actor->previous->next = actor->next;
}

struct SceneActor *Actor_FindById(struct SceneActorManager *manager, int id)
{
    struct SceneActor *actor = manager->head;
    while (actor) {
        if (actor->body.id == id)
            return actor;
        actor = actor->previous;
    }
    return 0;
}

struct SceneActor *Actor_Allocate(int unused, int variant)
{
    if (gSceneActorListManager) {
        int size = sizeof(union SceneActorAllocation);
        union SceneActorAllocation *actor = Heap_Alloc(size);
        if (actor) {
            Memory_Clear(actor, size);
            actor->scene.variant = variant;
            return &actor->scene;
        }
    }
    return 0;
}

int Actor_InitMotion(struct SceneActor *actor, int id, const struct ContactPosition *position,
                     int direction)
{
    int result;
    actor->direction = direction;
    SceneBody_Init(&actor->body, id, position, (u8)direction, 7, actor);
    result = SceneBody_SetPositionTarget(&actor->body, &actor->positionLink);
    SceneActorBody_SetFlags(&actor->body, 4);
    return result;
}

int Actor_InitDrawable(struct SceneActor *actor, int kind, int resourceId, int sequenceId,
                       int flags)
{
    void *drawable = &actor->drawable.common;
    int status = -1;
    int result;
    if (kind == 2) {
        struct DisplayKeyframeState *keyframes;
        status = DisplayAnimation_InitializeKeyframes(
            drawable, resourceId, flags, (const struct DisplayPosition *)&actor->body.position);
        keyframes = &actor->drawable.keyframe.keyframes;
        actor->defaultPaletteBank = keyframes->paletteIndex;
        SceneBody_SetKeyframeDisplay(&actor->body, keyframes);
    } else if (kind == 1) {
        struct SceneActorSequenceResource *part;
        status = DisplayAnimation_InitializeSequence(
            drawable, resourceId, sequenceId, flags,
            (const struct DisplayPosition *)&actor->body.position);
        part = &actor->drawable.sequence.resource;
        actor->defaultPaletteBank = part->paletteIndex;
        SceneBody_SetSprite(&actor->body, &actor->drawable.sequence.sprite);
    }
    actor->paletteBank = actor->defaultPaletteBank;
    result = DisplayAnimation_SetPriority(drawable, 2);
    if (status < 0)
        return -1;
    return result;
}

int Actor_InitShadow(struct SceneActor *actor, int resourceId, int shadowKind, int graphicId,
                     int size)
{
    actor->shadowKind = shadowKind;
    if (actor->shadowKind == 1) {
        Shadow_Initialize(&actor->shadow, resourceId, 1, size);
        ActorShadow_Enable(&actor->shadow);
    } else if (actor->shadowKind == 2) {
        ScaledShadow_Initialize(&actor->shadow, resourceId, size, size, size, size,
                                SCENE_ACTOR_SHADOW_MAX_HEIGHT, SCENE_ACTOR_SHADOW_MIN_HEIGHT,
                                SCENE_ACTOR_SHADOW_HEIGHT_SHIFT, SCENE_ACTOR_SHADOW_NEAR_SHIFT,
                                SCENE_ACTOR_SHADOW_CALLER_CONTROLLED);
        ScaledShadow_SetGraphic(&actor->shadow, SCENE_ACTOR_SHADOW_GRAPHICS, graphicId);
        ScaledShadow_Enable(&actor->shadow);
    }
    return 0;
}

u32 Actor_DestroyShadow(struct SceneActor *actor)
{
    u8 shadowKind = actor->shadowKind;
    if (shadowKind == 1)
        Shadow_Destroy(&actor->shadow);
    else if (shadowKind == 2)
        ScaledShadow_Destroy(&actor->shadow);
    return 0;
}

u32 Actor_DisableShadow(struct SceneActor *actor)
{
    u8 shadowKind = actor->shadowKind;
    if (shadowKind == 1)
        ActorShadow_Disable(&actor->shadow);
    else if (shadowKind == 2)
        ScaledShadow_Disable(&actor->shadow);
    return 0;
}

u32 Actor_EnableShadow(struct SceneActor *actor)
{
    u8 shadowKind = actor->shadowKind;
    if (shadowKind == 1)
        ActorShadow_Enable(&actor->shadow);
    else if (shadowKind == 2)
        ScaledShadow_Enable(&actor->shadow);
    return 0;
}

int Actor_RegisterMotion(struct SceneActor *actor)
{
    int result;
    if (TerrainOverlay_QueueAddActor(&actor->body) >= 0) {
        actor->motionRegistered = 1;
        result = 0;
    } else
        result = -1;
    return result;
}

int Actor_UnregisterMotion(struct SceneActor *actor)
{
    int result;
    if (actor->motionRegistered) {
        TerrainOverlay_QueueRemoveActor(&actor->body);
        actor->motionRegistered = 0;
        result = 0;
    } else
        result = -1;
    return result;
}

u32 Actor_SetPaletteBank(struct SceneActor *actor, u32 paletteBank)
{
    struct DisplayAnimation *drawable = &actor->drawable.common;
    actor->paletteBank = paletteBank;
    return DisplayAnimation_SelectPaletteBank(drawable, actor->paletteBank);
}

u32 Actor_SetDefaultPaletteBank(struct SceneActor *actor, u16 paletteBank)
{
    actor->defaultPaletteBank = paletteBank;
    return Actor_SetPaletteBank(actor, actor->defaultPaletteBank);
}

s32 Actor_ResetPaletteBank(struct SceneActor *actor)
{
    return Actor_SetPaletteBank(actor, actor->defaultPaletteBank);
}

int Actor_Destroy(struct SceneActor *actor)
{
    int result;
    if (gSceneActorListManager && actor->active) {
        Actor_UnlinkFromManager(gSceneActorListManager, actor);
        Actor_UnregisterMotion(actor);
        SceneBody_Unregister(&actor->body);
        DisplayAnimation_Destroy(&actor->drawable.common);
        Actor_DestroyShadow(actor);
        actor->active = 0;
        Heap_Free(actor);
        result = 0;
    } else
        result = -1;
    return result;
}

int Actor_RunCallbacks(void *context, struct SceneActor *actor)
{
    int i;
    if (!actor->active)
        return -1;
    for (i = 0; i < 4; i++)
        if (actor->callbacks[i])
            actor->callbacks[i](context, actor);
    return 0;
}
