#include "objects/breakable.h"
#include "scene/motion/scene_actor_terrain.h"
static u16 sLightFixtureResources[] = {0xF099, 0xB991, 0x999B};
/* LightFixture_NullCallback: Empty no-op function used as a placeholder/gap callback entry. */

struct PooledInteractable *LightFixture_FindFreeSlot(struct PooledInteractableManager *manager)
{
    struct PooledInteractable *slot = manager->slots;
    u32 i;
    for (i = 0; i < manager->count; i++, slot++) {
        if (slot->active == 0)
            return slot;
    }
    return 0;
}

/* Starts a new state. */
void LightFixture_EnterState(struct PooledInteractable *slot, u32 state)
{
    slot->state = state;
    slot->counter = 0;
    slot->entered = 1;
}

/* Returns 1 once after a state starts. */
u32 LightFixture_ConsumeEnteredFlag(struct PooledInteractable *slot)
{
    if (slot->entered) {
        slot->entered = 0;
        return 1;
    }
    return 0;
}

/* Collider callback: moves to state 3 or 4 when hit by the matching attack kind. */
void LightFixture_OnHit(struct SceneCollider *other, u32 unused, void *context)
{
    struct PooledInteractable *slot = context;
    if (slot->state == 1) {
        if (SceneCollider_ReadReactionFlags(other, 4))
            LightFixture_EnterState(slot, 3);
    } else if (slot->state == 2) {
        if (SceneCollider_ReadReactionFlags(other, 8))
            LightFixture_EnterState(slot, 4);
    }
}

s32 LightFixture_InitSlot(struct PooledInteractableManager *manager,
                          struct PooledInteractable *slot)
{
    struct SceneExtent dimensions, scale, offset;
    void *resource;
    struct SceneCollider *contact;
    slot->resource = manager->resources;
    resource = slot->resource;
    ZeroFill8(&dimensions);
    AnimSprite_InitCleared(&slot->drawable, resource, 0, 1, 2, 0, 60, &dimensions);
    Anim_SetKeyframes(&slot->drawable, slot->resource, 0, 1, 0);
    contact = &slot->collider;
    scale.x = 128;
    scale.y = 128;
    scale.z = 128;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(contact, slot->id, 0x4001, 0, 0, &scale, &offset);
    Collider_SetCallback(contact, LightFixture_OnHit, slot);
    Collider_SetPosition(contact, &slot->drawable.position, 0);
    Collider_Refresh(contact);
    return 0;
}

/* Runs the slot's script with (id, state-dependent flag, arg). */
void LightFixture_RunScript(struct PooledInteractable *slot)
{
    u32 a[3];
    struct PooledPackedArgs b;
    if (slot->script != 0) {
        a[0] = slot->id;
        if (slot->state == 3)
            a[1] = 1;
        else if (slot->state == 4)
            a[1] = 0;
        a[2] = slot->arg;
        b.flags = 3;
        b.args = a;
        Script_Call(slot->script, &b);
    }
}

/* Empty callback slot (gap function). */
void LightFixture_NullCallback(void)
{
}
static u16 sLightFixtureKeyframes[][2] = {{0, 1}, {0, 1}, {0, 1}};
static u16 sLightFixturePaletteBanks[] = {0x5E, 0x393, 0x333};

void LightFixture_UpdateAnimation(struct PooledInteractableManager *manager,
                                  struct PooledInteractable *slot)
{
    if (LightFixture_ConsumeEnteredFlag(slot)) {
        void *q = &slot->drawable;
        Anim_SetKeyframes(q, slot->resource, sLightFixtureKeyframes[slot->kind][0], 1, 0);
        if (slot->kind != 2)
            Anim_SelectPaletteBank(q, sLightFixturePaletteBanks[slot->kind] + 1);
        else
            Anim_SelectPaletteBank(q, sLightFixturePaletteBanks[2]);
    }
}

void LightFixture_Idle(struct PooledInteractableManager *manager, struct PooledInteractable *slot)
{
    if (LightFixture_ConsumeEnteredFlag(slot)) {
        void *drawable = &slot->drawable;
        Anim_SetKeyframes(drawable, slot->resource, sLightFixtureKeyframes[slot->kind][1], 1, 0);
        Anim_SelectPaletteBank(drawable, sLightFixturePaletteBanks[slot->kind]);
    }
    if (slot->timeout >= 0 && slot->counter >= slot->timeout)
        LightFixture_EnterState(slot, 4);
}

void LightFixture_React(struct PooledInteractableManager *manager, struct PooledInteractable *slot)
{
    if (LightFixture_ConsumeEnteredFlag(slot)) {
        void *drawable = &slot->drawable;
        Anim_SetKeyframes(drawable, slot->resource, sLightFixtureKeyframes[slot->kind][1], 1, 0);
        Anim_SelectPaletteBank(drawable, sLightFixturePaletteBanks[slot->kind]);
        slot->flash = 10;
        Sound_PlaySong(331);
        LightFixture_RunScript(slot);
    }
    if (slot->counter > 10)
        LightFixture_EnterState(slot, 2);
}

void LightFixture_Activate(struct PooledInteractableManager *manager,
                           struct PooledInteractable *slot)
{
    struct ContactPosition effect;
    if (LightFixture_ConsumeEnteredFlag(slot)) {
        Anim_SetKeyframes(&slot->drawable, slot->resource, sLightFixtureKeyframes[slot->kind][0], 1,
                          0);
        slot->flash = 10;
        LightFixture_RunScript(slot);
        if (slot->kind != 2) {
            Anim_SelectPaletteBank(&slot->drawable, sLightFixturePaletteBanks[slot->kind] + 1);
            effect = slot->drawable.position;
            effect.x = slot->drawable.position.x;
            effect.y = slot->drawable.position.y + 400;
            effect.z = slot->drawable.position.z;
            ImpactBurst_EmitDirectional(1, 2, 0x2001, 64, 0, 0, 0, 0, 4, 2, &effect);
            effect.x = slot->drawable.position.x - 64;
            effect.y = slot->drawable.position.y + 192;
            effect.z = slot->drawable.position.z + 64;
            ImpactBurst_EmitDirectional(1, 2, 0x2001, 64, 0, 0, 0, 0, 4, 2, &effect);
            effect.x = slot->drawable.position.x + 64;
            effect.y = slot->drawable.position.y + 192;
            effect.z = slot->drawable.position.z - 64;
            ImpactBurst_EmitDirectional(1, 2, 0x2001, 64, 0, 0, 0, 0, 4, 2, &effect);
        } else {
            effect = slot->drawable.position;
            effect.x = slot->drawable.position.x;
            effect.y = slot->drawable.position.y + 200;
            effect.z = slot->drawable.position.z;
            ImpactBurst_EmitDirectional(1, 2, 0x2001, 64, 0, 0, 0, 0, 4, 2, &effect);
        }
    }
    if (slot->counter > 10)
        LightFixture_EnterState(slot, 1);
}

/* Motion 1: steps along the route and moves the position by the step. */
void LightFixture_UpdateRouteMotion(struct PooledInteractable *slot)
{
    void *route = &slot->route;
    if (slot->delay != 0) {
        slot->delay--;
    } else {
        struct ContactPosition *position = &slot->drawable.position;
        u8 facing;
        struct ContactPosition step;
        u8 arrived;
        arrived = Route_GetMovementTowardCurrentPoint(route, position, &step, &facing, slot->range,
                                                      slot->range, slot->speed);
        if (arrived) {
            Route_AdvancePoint(route);
            slot->delay = Route_GetCurrentPointNodeId(route);
        }
        position->x += step.x;
        slot->drawable.position.z += step.z;
    }
}

/* Motion 2: copies the follow target's position, plus the height offset. */
void LightFixture_UpdateFollowMotion(struct PooledInteractable *s)
{
    struct ContactPosition *r = s->target;
    if (r != 0) {
        s->drawable.position.x = r->x;
        s->drawable.position.y = r->y + s->offset;
        s->drawable.position.z = r->z;
    }
}
static void (*sLightFixtureStateCallbacks[])() = {
    LightFixture_NullCallback, LightFixture_UpdateAnimation, LightFixture_Idle,
    LightFixture_React,        LightFixture_Activate,
};

s32 LightFixture_UpdateAll(struct PooledInteractableManager *manager)
{
    struct PooledInteractable *slot = manager->slots;
    u32 i;
    for (i = 0; i < manager->count; i++, slot++) {
        if (slot->active) {
            if (slot->region >= 0 && !sameRegion(slot->region)) {
                slot->drawable.flags |= 1;
                slot->collider.state |= 4;
            } else {
                slot->drawable.flags &= ~1;
                slot->collider.state &= ~4;
                sub_08249240(manager, slot, sLightFixtureStateCallbacks[slot->state]);
                if (slot->motion == 1)
                    LightFixture_UpdateRouteMotion(slot);
                else if (slot->motion == 2)
                    LightFixture_UpdateFollowMotion(slot);
                Anim_Step(&slot->drawable, slot->resource);
                Collider_SetPosition(&slot->collider, &slot->drawable.position, 0);
                if (slot->flash) {
                    slot->flash--;
                    if (!slot->flash)
                        slot->collider.state &= ~4;
                    else
                        slot->collider.state |= 4;
                }
                slot->counter++;
            }
        }
    }
}

s32 LightFixture_DestroyManager(struct PooledInteractableManager *manager)
{
    struct PooledInteractable *slot = manager->slots;
    u32 i;
    for (i = 0; i < manager->count; i++, slot++)
        if (slot->active) {
            Collider_Remove(&slot->collider);
            Anim_Remove(&slot->drawable);
        }
    if (manager->slots) {
        Heap_Free(manager->slots);
        manager->slots = 0;
    }
    gPooledInteractableManager = 0;
}

s32 LightFixture_InitManager(struct PooledInteractableManager *manager)
{
    s32 i;
    u32 bytes;
    struct PooledInteractable *slot;
    gPooledInteractableManager = manager;
    for (i = 0; i < 3; i++) {
        struct AnimSpriteResource *resource = ScriptProc_Start(0xcb05, sLightFixtureResources[i]);
        if (!resource)
            return -1;
        manager->resources[i] = *resource;
        ResourceHeader_Relocate(&manager->resources[i], resource);
    }
    manager->count = Script_GetKeywordValue(110, 8);
    bytes = manager->count * sizeof(struct PooledInteractable);
    manager->slots = Heap_Alloc(bytes);
    Memory_Clear(manager->slots, bytes);
    slot = manager->slots;
    for (i = 0; (u32)i < manager->count; i++, slot++)
        LightFixture_InitSlot(manager, slot);
#ifdef UBFIX
    // falls off the end with r0 left over from its last statement; the creator only tests
    // < 0, and this initializer has no failure path here
    return 0;
#endif
}

void *LightFixture_GetOrCreateManager(void)
{
    void *p;
    if (gPooledInteractableManager != 0)
        return (void *)gPooledInteractableManager;
    p = Task_Create(10, sizeof(struct PooledInteractableManager));
    if (p != 0) {
        Task_SetCallbacks(p, (void (*)(void))LightFixture_UpdateAll,
                          (void (*)(void))LightFixture_DestroyManager);
        if (LightFixture_InitManager(p) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

static inline s32 groundHeight(const struct ContactPosition *position)
{
    return SceneActorTerrain_GetHeight(SceneActorTerrain_GetCellIndex(position), position);
}

s32 LightFixture_ScriptCreate(void)
{
    struct ContactPosition position;
    struct PooledInteractableManager *manager = gPooledInteractableManager;
    struct PooledInteractable *slot;
    s32 placed;
    if (!manager)
        return -1;
    slot = LightFixture_FindFreeSlot(manager);
    if (!slot)
        return -1;
    slot->motion = 0;
    placed = 0;
    if (Script_SeekToKeyword('r')) {
        s32 route = Script_GetValue(), point = Script_GetValue(), mode = Script_GetValue();
        if (!Route_Start(&slot->route, route, point, mode))
            return -1;
        slot->motion = 1;
        slot->delay = Route_GetCurrentPointNodeId(&slot->route);
        slot->speed = Script_GetValue();
        slot->range = Script_GetValue();
        Path_GetPointPosition(&position, slot->route.current, 0);
        placed = 1;
    }
    if (Script_SeekToKeyword('t')) {
        s32 target = Script_GetValue();
        slot->offset = Script_GetValue();
        slot->target = MovingPlatform_GetPositionByName(target);
        if (!slot->target)
            return -1;
        slot->motion = 2;
        position = *slot->target;
        placed = 1;
    }
    if (Script_SeekToKeyword('P')) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
        placed = 1;
    }
    if (!placed)
        return -1;
    LightFixture_EnterState(slot, Script_GetKeywordValue('m', 1));
    slot->flags = Script_GetKeywordValue('f', 0);
    slot->timeout = Script_GetKeywordValue('d', 120);
    slot->id = Script_GetKeywordValue('n', 0);
    slot->kind = Script_GetKeywordValue('D', 0);
    slot->resource = &manager->resources[slot->kind];
    slot->script = Script_GetKeywordValue('p', 0);
    slot->arg = Script_GetKeywordValue('a', 0);
    if (slot->motion != 2)
        position.y = groundHeight(&position);
    if (Script_GetKeywordValue('M', 0))
        slot->region = Region_FindContaining(&position);
    else
        slot->region = -1;
    slot->drawable.position = position;
    slot->drawable.flags &= ~1;
    if (slot->state == 1) {
        Anim_SetKeyframes(&slot->drawable, slot->resource, sLightFixtureKeyframes[slot->kind][0], 1,
                          0);
        if (slot->kind != 2)
            Anim_SelectPaletteBank(&slot->drawable, sLightFixturePaletteBanks[slot->kind] + 1);
        else
            Anim_SelectPaletteBank(&slot->drawable, sLightFixturePaletteBanks[2]);
    } else {
        Anim_SetKeyframes(&slot->drawable, slot->resource, sLightFixtureKeyframes[slot->kind][1], 1,
                          0);
        Anim_SelectPaletteBank(&slot->drawable, sLightFixturePaletteBanks[slot->kind]);
    }
    Anim_LinkToList(&slot->drawable, 0);
    slot->active = 1;
    return 0;
}

void LightFixture_ScriptSetTimeout(void)
{
    struct PooledInteractableManager *manager = gPooledInteractableManager;
    if (manager) {
        s32 id = Script_GetKeywordValue('n', 0), timeout = Script_GetKeywordValue('d', -1);
        struct PooledInteractable *slot = manager->slots;
        u32 i;
        for (i = 0; i < manager->count; i++, slot++)
            if (slot->active == 1 && slot->id == id)
                slot->timeout = timeout;
    }
}

void LightFixture_ScriptSetState(void)
{
    struct PooledInteractableManager *manager = gPooledInteractableManager;
    if (manager != 0) {
        u32 id = Script_GetKeywordValue('n', 0);
        s32 state = Script_GetKeywordValue('m', -1);
        if (state != -1 && state <= 4) {
            struct PooledInteractable *slot = manager->slots;
            u32 i = 0;
            for (; i < manager->count; i++, slot++) {
                if (slot->active == 1 && slot->id == id)
                    LightFixture_EnterState(slot, state);
            }
        }
    }
}
