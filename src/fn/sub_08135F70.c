// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "scene_actor_reset.h"
#include "area_effect_link.h"
#include "render.h"
u8 SceneActorReaction_ApplyAreaDamage(void *);
void SceneActor_ClearReactionFlags(void *);
u8 SceneActorBehavior_DispatchFlaggedCategory(void *);
void SceneActorMovement_ProjectProbe(void *, u32, u32);
void SceneActorBehavior_PlayReactionSound(void *);
void SceneActorReaction_RecordDefeat(void *);
void SceneActorTerrain_ClearCollisionTimers(void *);
void SceneHud_SetTimedState(u32, s32, s32, s32, s32, s32);
void CpuSet(const void *, void *, u32);
void DamageNumberDisplay_Show(void *, s32, u32, void *, void *, u32);
void AnimData_SelectPaletteBank(void *, s32);

/* Tentative damage/HUD properties within the common actor record. */
struct SceneActorDamageProperties {
    u8 unknown0[0x9A];
    s16 hudParameter;
    u8 unknown9C[0x14];
    u16 maxHealth;
    s16 hudKind;
    u8 unknownB4[0x12E];
    u16 damagePaletteBank;
    u8 unknown1E4[0x128];
    u16 reactionTimer;
};
struct SceneActorDamageDrawable {
    u8 unknown0[0x2C];
    u8 paletteAnimation[0x3C];
    u8 *palette;
};

static inline u8 Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}
static inline u8 HasPendingHit(struct SceneActorRegistryResetView *actor)
{
    if (actor->field2E6 == 0)
        return 0;
    return 1;
}
static inline s32 LocalPlayer(void)
{
    if (!gLinkSession)
        return -1;
    return gLinkSession->localPlayer;
}
static inline u16 OwnershipFlagBits(u32 value, u32 mask)
{
    return value & mask;
}
static inline u8 ShouldShowDamage(struct SceneActorRegistryResetView *actor)
{
    if (Test(gEngineFlags, 0x4800)) {
        u32 *owner = &actor->field2E0;
        u32 mask = *owner;
        if (!OwnershipFlagBits(mask, 0x20) && mask) {
            switch (LocalPlayer()) {
                case 0:
                    if (*owner != 1)
                        return 0;
                    break;
                case 1:
                    if (*owner != 2)
                        return 0;
                    break;
                case 2:
                    if (*owner != 4)
                        return 0;
                    break;
                case 3:
                    if (*owner != 8)
                        return 0;
                    break;
            }
        }
    }
    return 1;
}
static inline u8 IsDown(struct SceneActorRegistryResetView *actor, u32 flags)
{
    if (actor) {
        {
            u32 mask = 0x40;
            register u32 bits asm("r0") = mask & flags;
            if (bits)
                return 1;
        }
        {
            u32 mask = 0x20000;
            /* Keep r4 unavailable during the status and signed-health loads. */
            register u32 scratch asm("r4");
            asm volatile("" : "=r"(scratch));
            if (actor->flags2D0 & mask)
                return 1;
            if (actor->health <= 0)
                return 1;
            asm volatile("" : : "r"(scratch));
        }
    }
    return 0;
}
static inline u8 IsDownAtHealth(struct SceneActorRegistryResetView *actor, u32 flags, s16 *health)
{
    if (actor) {
        {
            u32 mask = 0x40;
            register u32 bits asm("r0") = mask & flags;
            if (bits)
                return 1;
        }
        {
            u32 mask = 0x20000;
            if (actor->flags2D0 & mask)
                return 1;
        }
        if (*health <= 0)
            return 1;
    }
    return 0;
}
static inline void UpdateHitFlagsShared(struct SceneActorRegistryResetView *actor, u16 *flags2D4,
                                        u32 *flags2CC, s16 *health)
{
    u32 flags = *flags2D4;
    if (flags) {
        u32 down = IsDownAtHealth(actor, flags, health);
        if (down) {
            u32 zero = 0;
            *flags2D4 = 0x40;
            actor->field2E6 = zero;
            {
                u16 *flags2D6 = &actor->flags2D6;
                s32 mask = ~0x980;
                *flags2D6 &= mask;
            }
            return;
        }
        {
            u32 mask = 0x803E;
            flags = *flags2D4;
            if (!(mask & flags))
                goto clearShared;
        }
        {
            {
                s32 mask = ~0x201;
                register u32 value asm("r0") = mask & flags;
                *flags2D4 = value;
            }
            {
                u32 mask = ~0x4000;
                *flags2CC &= mask;
            }
            {
                struct SceneActorReactionMotion *motion = (void *)&actor->fieldDC;
                s32 mask = ~0x10;
                motion->flags &= mask;
            }
            {
                u32 test = 0x20;
                if (!(*flags2D4 & test)) {
                    u32 mask = ~0x80;
                    *flags2CC &= mask;
                }
            }
            {
                u32 *flags2D0 = &actor->flags2D0;
                u32 mask = 0xFFEFFFFB;
                *flags2D0 &= mask;
            }
            {
                u32 bit = 0x400;
                actor->flags2D6 |= bit;
            }
            actor->field2E6 = down;
            {
                u32 bit = 0x2000;
                *flags2CC |= bit;
            }
            return;
        }
    }
clearShared: {
    u32 mask = ~0x2000;
    *flags2CC &= mask;
}
}

static inline void Fill(u32 *zero, void *dst)
{
    *zero = 0;
    CpuSet(zero, dst, 0x05000002);
}

u8 SceneActorReaction_ResolveDamage(struct SceneActorRegistryResetView *actor)
{
    u16 *flags2D4;
    s16 *health;
    u32 mode;
    u32 *flags2D8;
    u32 *flags2CC;
    u32 updated;
    u32 four;
    u32 bits;
    if (!HasPendingHit(actor)) {
        if (SceneActorReaction_ApplyAreaDamage(actor)) {
            u16 *p = &actor->flags2D4;
            u32 flags = *p;
            flags2D4 = p;
            if (flags) {
                u32 down = IsDown(actor, flags);
                if (down) {
                    u32 zero = 0;
                    *flags2D4 = 0x40;
                    actor->field2E6 = zero;
                    {
                        u16 *flags2D6 = &actor->flags2D6;
                        s32 mask = ~0x980;
                        *flags2D6 &= mask;
                    }
                    goto fallbackDone;
                }
                {
                    u32 mask = 0x803E;
                    flags = *flags2D4;
                    if (!(mask & flags))
                        goto fallbackClear;
                }
                {
                    u32 *flags2CC;
                    {
                        s32 mask = ~0x201;
                        register u32 value asm("r0") = mask & flags;
                        *flags2D4 = value;
                    }
                    flags2CC = &actor->flags2CC;
                    {
                        u32 mask = ~0x4000;
                        *flags2CC &= mask;
                    }
                    {
                        struct SceneActorReactionMotion *motion = (void *)&actor->fieldDC;
                        s32 mask = ~0x10;
                        motion->flags &= mask;
                    }
                    {
                        u32 test = 0x20;
                        if (!(*flags2D4 & test)) {
                            u32 mask = ~0x80;
                            *flags2CC &= mask;
                        }
                    }
                    {
                        u32 *flags2D0 = &actor->flags2D0;
                        u32 mask = 0xFFEFFFFB;
                        *flags2D0 &= mask;
                    }
                    {
                        u32 bit = 0x400;
                        actor->flags2D6 |= bit;
                    }
                    actor->field2E6 = down;
                    {
                        u32 bit = 0x2000;
                        *flags2CC |= bit;
                    }
                    goto fallbackDone;
                }
            }
        fallbackClear: {
            u32 *flags2CC = &actor->flags2CC;
            u32 mask = ~0x2000;
            *flags2CC &= mask;
        }

        fallbackDone:
            SceneActor_ClearReactionFlags(actor);
            return 1;
        }
        return 0;
    }
    if (SceneActorBehavior_DispatchFlaggedCategory(actor))
        return 1;
    SceneActor_ClearReactionFlags(actor);
    SceneActorMovement_ProjectProbe(actor, actor->colliderA.responseParameter,
                                    actor->colliderA.responseParameter);
    {
        u32 d = actor->reactionSoundVariant;
        s16 *h = &actor->health;
        u16 *hitFlags;
        register u32 v asm("r2");
        *h -= d;
        updated = 0x20;
        hitFlags = &actor->flags2D4;
        updated |= *hitFlags;
        *hitFlags = updated;
        v = actor->field2E6;
        four = 4;
        bits = four & v;
        mode = 1;
        flags2D4 = hitFlags;
        health = h;
        if (bits)
            mode = four;
    }
    {
        u32 *f = &actor->field2D8;
        u32 blocked = *f & 0x20000;
        flags2CC = &actor->flags2CC;
        flags2D8 = f;
        if (blocked)
            goto done;
    }
    {
        if (mode & four) {
            updated &= four;
            if (!updated) {
                SceneActorBehavior_PlayReactionSound(actor);
                ((struct SceneActorDamageProperties *)actor)->reactionTimer = 12;
            }
        }
        flags2CC = &actor->flags2CC;
        if (mode) {
            {
                u16 bank = ((struct SceneActorDamageProperties *)actor)->damagePaletteBank;
                if (actor->drawableKind == 0)
                    AnimData_SelectPaletteBank(
                        ((struct SceneActorDamageDrawable *)actor->drawable)->paletteAnimation,
                        bank);
                else
                    ((struct SceneActorDamageDrawable *)actor->drawable)->palette =
                        gPaletteBankData + (bank * 32);
            }
            {
                u32 eight = 8;
                actor->field1E8 = eight;
            }
            {
                u32 check = mode & 4;
                flags2CC = &actor->flags2CC;
                if (check && (actor->category == 0x19)) {
                    {
                        u32 bit = 0x2000000;
                        *flags2CC |= bit;
                    }
                    {
                        u32 v = 0x41;
                        actor->field1EA = v;
                    }
                }
                {
                    u32 bit = 0x8000;
                    *flags2CC |= bit;
                }
            }
            if (ShouldShowDamage(actor)) {
                u32 zero;
                u32 buffer[2];
                register u32 one asm("r9");
                {
                    s32 h = *health;
                    s32 maxh = ((struct SceneActorDamageProperties *)actor)->maxHealth;
                    s32 kind = ((struct SceneActorDamageProperties *)actor)->hudKind;
                    s32 param = ((struct SceneActorDamageProperties *)actor)->hudParameter;
                    u32 id = actor->id;
                    one = 1;
                    SceneHud_SetTimedState(id, h, maxh, kind, mode >> 2, param);
                }
                Fill(&zero, buffer);
                if (actor->reactionSoundVariant || (!((*flags2D8) & 0x20000)))
                    DamageNumberDisplay_Show(&actor->colliderA, actor->reactionSoundVariant, 0,
                                             &actor->position, buffer, one);
            }
        }
    }
done: {
    u32 keep = 0x80;
    u32 value = *flags2CC;
    keep &= value;
    *flags2CC = (value & 0xFFFEBE3F) | keep;
}

    SceneActorReaction_RecordDefeat(actor);
    UpdateHitFlagsShared(actor, flags2D4, flags2CC, health);
    SceneActorTerrain_ClearCollisionTimers(actor);
    return 1;
}
