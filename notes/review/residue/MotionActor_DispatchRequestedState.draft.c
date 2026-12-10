#include "global.h"
#include "engine/engine_pause.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "minigames/coffin_bike/coffin_bike.h"
void Hud_SetMode(s32);
void CoffinBike_UpdateFinishDeparture(void);
void CoffinBike_UpdateDefeatEffects(void);
void CoffinBike_DispatchCommands(struct CoffinBike *);
void ActorStats_ApplyPendingIncrement(struct CoffinBikeMotion *);
void StageIconDisplay_Create(u32, u32, void (*)(void), void *);
static inline u8 TestDamageFlags(struct CoffinBikeMotion *state, u32 mask)
{
    if (state->damageFlags & mask)
        return 1;
    return 0;
}
static inline void ClearMotionFlags(struct CoffinBikeMotion *state, u8 mask)
{
    state->damageFlags &= ~mask;
}
static inline u32 CoffinBike_ReadFlags(struct CoffinBike *p)
{
    return p->flags;
}
static inline u8 Inactive(struct CoffinBike *p)
{
    if (p) {
        if (CoffinBike_ReadFlags(p) & 1)
            return 1;
    }
    return 0;
}
static inline void SetState(struct CoffinBike *p, void (*callback)(void))
{
    p->active = 1;
    p->update = (void (*)(void *))callback;
    p->timer = 0;
}
void MotionActor_DispatchRequestedState(struct CoffinBike *actor)
{
    struct CoffinBikeMotion *state = &actor->motion;

    actor->flags = 0;
    if (TestDamageFlags(&actor->motion, 4)) {
        ClearMotionFlags(state, 7);
        SetState(actor, CoffinBike_UpdateFinishDeparture);
        if (!Engine_PauseBits(0x800))
            StageIconDisplay_Create(1, 0, 0, actor);
        state->damageTimer = 0;
        state->palette.pendingDamage = 0;
    } else if (TestDamageFlags(state, 2)) {
        ClearMotionFlags(state, 2);
        SetState(actor, CoffinBike_UpdateDefeatEffects);
        return;
    }
    CoffinBike_DispatchCommands(actor);
    if (!Inactive(actor))
        ActorStats_ApplyPendingIncrement(state);
}
