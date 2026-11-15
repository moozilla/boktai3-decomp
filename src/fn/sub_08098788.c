#include "global.h"

#include "scene_actor_reset.h"
#include "engine.h"
#include "player.h"
#include "ram.h"
void ActorShadow_Disable(void *);
void Ghost_TickVisibilityTransition(void *);
void ActorTick_DecrementCounterAA(void *);
void ActorVisibility_TickRevealDelay(void *);
void Ghost_UpdateRandomDestination(void *);
void Ghost_ReactToPlayerMovement(void *);
void SceneActor_EasePlayerHeight(void *);
struct GhostVisibilityPlayer {
    u8 unknown0[0x448];
    u32 flags;
    u8 unknown44C[0xE8];
    u16 interactionMode;
    u16 unknown536;
    u16 passageState;
};
struct GhostVisibilityGameState {
    u8 unknown0[0x868];
    u32 flags;
    u8 unknown86C[0xA];
    s16 revealCount;
};
struct GhostVisibilityDrawable {
    u32 flags;
};
struct GhostVisibilityTileDrawable {
    u8 unknown0[0x28];
    u32 flags;
};
struct GhostVisibilityShadowView {
    u8 unknown0[0x320];
    u8 shadow[1];
};
static inline u8 GhostVisibility_TestValue(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}
struct GhostVisibilityState {
    u8 unknown0[0x558];
    u32 flags;
    u8 unknown55C[0x56];
    u16 transitionTicks;
};
static inline u8 GhostVisibility_TestFlags(struct GhostVisibilityState *p, u32 mask)
{
    if (p->flags & mask)
        return 1;
    return 0;
}
static inline u32 GhostVisibility_ReadFlags(struct GhostVisibilityState *state)
{
    return state->flags;
}
static inline void GhostVisibility_WriteFlags(struct GhostVisibilityState *state, u32 value)
{
    state->flags = value;
}
static inline u32 GhostVisibility_ReadActorFlags16(struct SceneActorRegistryResetView *actor,
                                                   u32 inputMask)
{
    u32 mask = inputMask;
    u16 *flags;
    flags = &actor->flags2D4;
    return *flags & mask;
}
static inline u32 GhostVisibility_ReadActorFlags32(struct SceneActorRegistryResetView *actor,
                                                   u32 inputMask)
{
    u32 mask = inputMask;
    u32 *flags;
    flags = &actor->flags2D0;
    return *flags & mask;
}
static inline u8 GhostVisibility_IsUnavailable(struct SceneActorRegistryResetView *input)
{
    struct SceneActorRegistryResetView *actor = input;
    if (actor) {
        if (GhostVisibility_ReadActorFlags16(actor, 0x40) ||
            GhostVisibility_ReadActorFlags32(actor, 0x20000) || actor->health <= 0)
            return 1;
    }
    return 0;
}
static inline u8 GhostVisibility_IsHidden(struct SceneActorRegistryResetView *actor)
{
    u32 mask = 1;
    if (actor->drawableKind == 0)
        return GhostVisibility_TestValue(((struct GhostVisibilityDrawable *)actor->drawable)->flags,
                                         mask);
    else
        return GhostVisibility_TestValue(
            ((struct GhostVisibilityTileDrawable *)actor->drawable)->flags, mask);
}
static inline u8 GhostVisibility_IsPlayerInPassage(void)
{
    struct GhostVisibilityPlayer *p = *(void **)gPlayers;
    if (p) {
        u32 passage = p->passageState;
        u32 result = 0;
        if (passage && p->interactionMode == 4)
            result = 1;
        return result;
    }
    return 0;
}
static inline u8 GhostVisibility_IsPassageActive(void)
{
    u32 passage = gPlayerPassageState;
    u32 result = 0;
    if (passage && gPlayerInteractionMode == 4)
        result = 1;
    return result;
}
static inline u8 GhostVisibility_TestGameFlags(u32 mask)
{
    if (((struct GhostVisibilityGameState *)gGameState)->flags & mask)
        return 1;
    return 0;
}
static inline u32 GhostVisibility_PlayerSuppressesReveal(struct GhostVisibilityPlayer *p)
{
    u32 *flags = &p->flags;
    u32 mask = 0x10;
    return *flags & mask;
}

u32 Ghost_UpdateVisibility(struct SceneActorRegistryResetView *actor)
{
    struct SceneActorRegistryResetView *savedActor = actor;
    struct GhostVisibilityState *state;

    {
        struct ContactCollider *c = &actor->colliderB;
        c->flags |= 4;
    }
    if (GhostVisibility_ReadActorFlags16(actor, 0x4000)) {
        if (GhostVisibility_TestFlags((struct GhostVisibilityState *)actor, 0x200)) {
            ((struct GhostVisibilityDrawable *)actor->drawable)->flags |= 1;
            ActorShadow_Disable(((struct GhostVisibilityShadowView *)actor)->shadow);
            {
                s8 mask = ~0x20;
                u32 *flags = &((struct GhostVisibilityState *)savedActor)->flags;
                *flags &= mask;
            }
        } else
            Ghost_TickVisibilityTransition(actor);
        ActorTick_DecrementCounterAA(actor);
        goto finish;
    }
    state = actor->context;
    if (!GhostVisibility_IsUnavailable(actor)) {
        s32 reveal;
        if (GhostVisibility_TestValue(gEngineFlags, 0x4800)) {
        }
        if (GhostVisibility_TestFlags(state, 0x100)) {
            reveal = GhostVisibility_TestGameFlags(0x20);
        } else
            reveal = ((struct GhostVisibilityGameState *)gGameState)->revealCount;
        if (reveal > 0) {
            u32 mode;
            if (gEngineFlags & 0x800)
                mode = GhostVisibility_IsPlayerInPassage();
            else {
                if (gWeatherCollisionTimer > 0)
                    goto hide;
                if ((*(struct GhostVisibilityPlayer **)gPlayers) &&
                    GhostVisibility_PlayerSuppressesReveal(
                        *(struct GhostVisibilityPlayer **)gPlayers))
                    goto hide;
                mode = GhostVisibility_IsPassageActive();
            }
            if (mode)
                goto hide;
            if (!GhostVisibility_TestFlags(state, 0x40)) {
                u32 hidden = GhostVisibility_IsHidden(actor);
                if (!hidden) {
                    state->transitionTicks = hidden;
                    {
                        u32 mask = ~0x20;
                        u32 value = GhostVisibility_ReadFlags(state) & mask;
                        GhostVisibility_WriteFlags(state, value | 0x40);
                    }
                }
            }
        } else {
        hide:
            if (!GhostVisibility_TestFlags(state, 0x20)) {
                if (GhostVisibility_IsHidden(actor)) {
                    state->transitionTicks = 0;
                    {
                        u32 mask = ~0x40;
                        u32 value = GhostVisibility_ReadFlags(state) & mask;
                        GhostVisibility_WriteFlags(state, value | 0x20);
                    }
                }
            }
        }
    }
    Ghost_TickVisibilityTransition(actor);
    ActorVisibility_TickRevealDelay(actor);
    Ghost_UpdateRandomDestination(actor);
    Ghost_ReactToPlayerMovement(actor);
finish:
    SceneActor_EasePlayerHeight(actor);

    return 1;
}
