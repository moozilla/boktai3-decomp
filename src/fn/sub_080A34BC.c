// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "scene_actor_reset.h"
#include "engine.h"

struct SpiderActionContext {
    u8 unknown0[0x62A];
    u16 delay;
    u16 flags;
};

void Spider_SelectRandomEntry(void *);
void SceneActorMovement_ResolveRoutePosition(void *);
void SceneActorPlacement_TriggerTetherAction(void *);
s32 SceneActor_IsWithinTetherRange(void *, u32, u32);
void Spider_SelectRecoveryRoute();

static inline u8 Spider_TakeEntry(u8 *p)
{
    if (*p) {
        *p = 0;
        return 1;
    }
    return 0;
}

static inline u8 Spider_TestFlags(struct SpiderActionContext *ctx, u32 mask)
{
    if (ctx->flags & mask)
        return 1;
    return 0;
}

static inline void Spider_SetControl(struct SceneActorRegistryResetView *a, void *callback,
                                     u32 kind, u8 zero)
{
    a->field2B2 = 1;
    a->field2B0 = zero;
    a->field2B5 = kind;
    a->target = callback;
    a->field2C8 = zero;
    {
        u32 *flags = &a->flags114;
        u32 mask = ~1;
        *flags &= mask;
    }
    a->word104 = zero;
}

static inline void Spider_SetState(struct SceneActorRegistryResetView *a, u8 behavior, u8 zero)
{
    a->state2A8 = zero;
    a->phase2A9 = zero;
    a->behavior2AA = behavior;
    a->counter2AC = zero;
    a->field2B1 = 1;
}

static inline u32 Spider_ReadRandom(const u16 *table, u32 index)
{
    return table[index];
}

// confidence=low: selects delayed or alternate route recovery after the entry wait.
void sub_080A34BC(struct SceneActorRegistryResetView *a)
{
    struct SceneActorRegistryControlGroup *group = &a->group;
    struct SpiderActionContext *ctx = a->context;

    if (Spider_TakeEntry(&a->field2B1)) {
        Spider_SetControl(a, a->savedTarget, 0, 0);
        a->field2C2 = 0x40;
    }
    if ((u8)Callback_InvokeActor(a, a->update270))
        return;
    {
        u8 status = Spider_TestFlags(ctx, 4);
        if (status) {
            if ((u8)SceneActor_IsWithinTetherRange(a, 0x40, 0x40)) {
                a->field2C2 = 0x40;
                Spider_SelectRandomEntry(group + 1);
                SceneActorMovement_ResolveRoutePosition(a);
                ctx->delay = 0;
                Spider_SetState(a, 15, 0);
                Spider_SetControl(a, Spider_SelectRecoveryRoute, 0x22, 0);
            } else {
                SceneActorPlacement_TriggerTetherAction(a);
            }
            return;
        }
        if ((s32)a->counter2AC > 60) {
            register const u16 *table asm("r12");
            u32 *counter;
            u32 mask;
            register u32 index asm("r5");
            u32 counterValue;
            u32 behavior;
            Spider_SelectRandomEntry(group + 1);
            SceneActorMovement_ResolveRoutePosition(a);
            if (a->paletteOffset == 0) {
                table = gRandomTable;
                counter = &gRandomIndex;
                counterValue = *counter;
                index = counterValue + 1;
                mask = 1023;
                index &= mask;
                *counter = index;
                if ((Spider_ReadRandom(table, index) & 3) == 0) {
                    behavior = 7;
                    goto alternate;
                }
            } else {
                register const u16 *source asm("r0") = gRandomTable;
                asm("" : "+r"(source));
                table = source;
                counter = &gRandomIndex;
                counterValue = *counter;
                index = counterValue + 1;
                mask = 1023;
                index &= mask;
                asm("" : : "r"(counterValue));
                *counter = index;
                if ((Spider_ReadRandom(table, index) & 7) != 0) {
                    behavior = 7;
                    goto alternate;
                }
            }
            Spider_SetState(a, 15, status);
            Spider_SetControl(a, Spider_SelectRecoveryRoute, 0x22, status);
            counterValue = (index + 1) & mask;
            *counter = counterValue;
            ctx->delay = (Spider_ReadRandom(table, counterValue) & 0x7F) + 60;
            return;
        alternate:
            Spider_SetState(a, behavior, status);
            Spider_SetControl(a, a->entryTarget228, 1, status);
        } else {
            a->counter2AC++;
        }
    }
}
