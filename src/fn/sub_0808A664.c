#include "global.h"
struct ContactPosition {
    s16 x, y, z, pad;
} __attribute__((aligned(4)));
void sub_08085DD0(void);
void SceneActorReaction_RestoreAfterDelay(void);
void SceneActorAnimation_SelectDirectionalEntry(void *, s32);
s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);
s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);

struct GhoulDelay {
    u8 unknown0[8];
    u8 state, phase, behavior, kind;
    u32 duration;
    void *control;
};
struct GhoulGroup {
    u8 unknown0[0x48];
    void *delayControl;
    u8 unknown4C[0x40];
    struct GhoulDelay delay;
    u8 unknownA0[0x15C];
    void *route;
    u8 unknown200[0x24];
    void *fallback;
};
struct GhoulContext {
    u8 unknown0[0x62C];
    struct ContactPosition destination;
    u8 unknown634[8];
    u16 timer, duration;
    u8 unknown640[0xA];
    u16 delay;
};
struct GhoulActor {
    u8 unknown0[0x5C];
    struct ContactPosition position, motion;
    u8 unknown6C[0x98];
    u32 word104;
    u8 unknown108[0xC];
    u32 flags114;
    u8 unknown118[0x104];
    void *control;
    u8 unknown220[0x88];
    u8 state, phase, behavior, unknown2AB;
    u32 counter;
    u8 finished, arrived, prepared, unknown2B3[2], kind;
    u8 unknown2B6[0x12];
    u16 timer;
    u8 unknown2CA[6];
    u32 flags2D0;
    u16 flags2D4;
    u8 unknown2D6[0xFA];
    struct GhoulContext *context;
    struct GhoulGroup group;
};
static inline u8 Ghoul_TakeArrival(struct GhoulActor *actor)
{
    if (actor->arrived) {
        actor->arrived = 0;
        return 1;
    }
    return 0;
}
static inline void Ghoul_SetControl(struct GhoulActor *actor, void *callback, u32 kind)
{
    actor->prepared = 1;
    actor->finished = 0;
    actor->kind = kind;
    actor->control = callback;
    actor->timer = 0;
    {
        u32 *field = &actor->flags114;
        u32 mask = ~1;
        *field &= mask;
    }
    actor->word104 = 0;
}
static inline void Ghoul_SetState(struct GhoulActor *actor, u32 state, u32 phase, u32 behavior)
{
    actor->state = state;
    actor->phase = phase;
    actor->behavior = behavior;
    actor->counter = 0;
    actor->arrived = 1;
}
static inline void Ghoul_SaveDelay(struct GhoulDelay *delay, u32 duration, void *control,
                                   u32 behavior)
{
    delay->duration = duration;
    delay->control = control;
    delay->state = 0;
    delay->phase = 0;
    delay->behavior = behavior;
}
static inline void Ghoul_SetFlags(struct GhoulActor *actor, u32 mask)
{
    actor->flags2D4 = mask | actor->flags2D4;
}
static inline void Ghoul_ClearFlags(struct GhoulActor *actor, u32 bits)
{
    actor->flags2D4 &= ~bits;
}
static inline u8 Ghoul_TryRoute(struct GhoulActor *actor, void *route,
                                struct ContactPosition *position,
                                struct ContactPosition *destination)
{
    s32 result;
    if (!Nav_IsPositionInMesh(route, position, destination)) {
        Ghoul_ClearFlags(actor, 0x200);
        return 0;
    } else {
        result = Terrain_ApplyBlocked(route, position, destination);
        if (result) {
            if (result != 2)
                Memory_Clear(&actor->motion, 8);
            return 1;
        } else {
            Ghoul_ClearFlags(actor, 0x200);
            return 0;
        }
    }
}
/* Tentative: consume route arrival, then start a delayed recovery when control finishes. */
void sub_0808A664(struct GhoulActor *actor)
{
    struct GhoulGroup *group = &actor->group;
    struct GhoulContext *context = actor->context;
    if (Ghoul_TakeArrival(actor)) {
        Ghoul_SetFlags(actor, 0x100);
        Ghoul_SetControl(actor, sub_08085DD0, 0x23);
        context->timer = context->duration;
    }
    if (actor->finished) {
        Ghoul_ClearFlags(actor, 0x100);
        {
            u32 *field = &actor->flags2D0;
            u32 mask = ~4;
            *field = mask & *field;
        }
        SceneActorAnimation_SelectDirectionalEntry(actor, 0);
        Ghoul_SaveDelay(&group->delay, context->delay, group->delayControl, 12);
        Ghoul_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        Ghoul_SetState(actor, 3, 0, 0);
        if (!Ghoul_TryRoute(actor, group->route, &actor->position, &context->destination))
            Callback_InvokeActor(actor, group->fallback);
    } else {
        actor->counter++;
    }
}
