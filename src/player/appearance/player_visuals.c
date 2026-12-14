#include "system/inventory/accessory.h"
#include "link/wireless/wireless_equipment.h"
#include "system/game_state/game_state_flags.h"
#include "player/equipment_flags.h"
#include "ui/town/shop_actions.h"
#include "player/player_status_flags.h"
#include "player/appearance/player_visuals.h"
#include "engine/ram.h"
#include "player/player_slot_status.h"
#include "effects/bat_flock.h"
/* Tentative role: select an effect flag from actor and global state. */

s32 Player_GetVisualEffectFlags(struct Player *s)
{
    s32 result = 0;
    if (s->actionMode == PLAYER_MODE_SOL_TRANCE)
        return 0;
    if (!GameState_TestWorldFlags(2)) {
        if (s->statusFlags & 16)
            result = 8;
    } else {
        if (s->statusFlags & 16)
            result = 4;
    }
    return result;
}

void Player_LoadVisualParameters(struct Player *p)
{
    const u16 *colors;
    s32 index;
    if (p->baseActionVariant <= 9) {
        colors = (const u16 *)(gPaletteBankData + 0x6A0);
        index = p->baseActionVariant;
    } else {
        colors = (const u16 *)(gPaletteBankData + 0x2F60);
        index = p->baseActionVariant;
        index -= 10;
    }
    colors += index * 3;
    p->basePalette[5] = *colors++;
    p->basePalette[6] = *colors++;
    p->basePalette[13] = *colors;
}

static inline u16 Player_BlendColor(const u16 *source, const u16 *base, const u8 *brightnessPtr,
                                    s32 sourceWeight, s32 baseWeight, s32 shift)
{
    s32 r, g, b, brightness, red;
    s32 br, bg, bb;
    red = *source & 31;
    brightness = *brightnessPtr;
    r = red + brightness;
    if (r > 31)
        r = 31;
    g = ((*source >> 5) & 31) + brightness;
    if (g > 31)
        g = 31;
    b = ((*source >> 10) & 31) + brightness;
    if (b > 31)
        b = 31;
    br = (*base) & 31;
    bg = ((*base) >> 5) & 31;
    bb = ((*base) >> 10) & 31;
    r = ((sourceWeight * r) + (baseWeight * br)) >> shift;
    g = ((g * sourceWeight) + (baseWeight * bg)) >> shift;
    b = ((sourceWeight * b) + (baseWeight * bb)) >> shift;
    return ((b << 10) | (g << 5)) | r;
}

void Player_BlendVisualPalette(struct Player *p, const u16 *input, s32 sourceWeight, s32 baseWeight,
                               s32 shift)
{
    const u16 *source;
    u16 *base;
    s32 i;
    const u8 *brightnessPtr;
    const u8 *alternateBrightness;
    if (sourceWeight == 0) {
        if (!p->unk419)
            p->animation.palette = p->basePalette;
        else
            p->visualObject->palette = p->basePalette;
        return;
    }
    source = input;
    if (!p->unk419) {
        u16 **palette;
        i = 0;
        palette = &p->animation.palette;
        base = p->basePalette;
        brightnessPtr = p->unkAC6;
        for (; i <= 15; i++) {
            if (i == 5 || i == 6 || i == 13)
                base[16] = *base;
            else
                base[16] =
                    Player_BlendColor(source, base, brightnessPtr, sourceWeight, baseWeight, shift);
            source++;
            base++;
        }
        *palette = p->workPalette;
    } else {
        i = 0;
        alternateBrightness = p->unkAC6;
        base = p->basePalette;
        while (1) {
            base[16] = Player_BlendColor(source, base, alternateBrightness, sourceWeight,
                                         baseWeight, shift);
            source++;
            base++;
            if (++i > 15)
                break;
        }
        p->visualObject->palette = p->workPalette;
    }
}

void PaletteFade_ApplyBrightenedPalette(struct Player *);
void Player_BlendVisualPalette(struct Player *, const u16 *, s32, s32, s32);
s32 Player_GetUsableEnchantment(struct Player *);

static inline s32 Player_GetPalettePulseWeight(const u16 *timer)
{
    s32 value;
    if (*timer <= 31)
        value = *timer;
    else if (*timer <= 47)
        value = 32;
    else if (*timer <= 79)
        value = 80 - *timer;
    else
        value = 0;
    return value;
}

void Player_UpdateVisualPalette(struct Player *p, u32 requestedMode)
{
    s32 intensity;
    s32 effect;
    s32 weight;
    const u16 *source;
    s32 i;
    if (p->actionVariant != p->baseActionVariant) {
        p->baseActionVariant = p->actionVariant;
        Player_LoadVisualParameters(p);
    }
    intensity = Player_GetVisualEffectFlags(p);
    if ((s16)p->savedSpriteResource != requestedMode || p->unkAC6[0] != intensity) {
        p->savedSpriteResource = requestedMode;
        p->unkAC6[0] = intensity;
        PaletteFade_ApplyBrightenedPalette(p);
    }
    if (!p->actionEighteenDuration) {
        if (gEngineFlags & 0x1000)
            effect = WirelessGame_GetSelectedEquipmentEffect(p->actionRequest.kind) - 1;
        else
            effect = Player_GetUsableEnchantment(p);
        if (effect >= 0) {
            p->actionRequestHold = effect + 0x16E;
            source = (u16 *)(gPaletteBankData + p->actionRequestHold * 32);
            weight = Player_GetPalettePulseWeight(&p->actionRequestTimer);
            Player_BlendVisualPalette(p, source, weight, 32 - weight, 5);
            if (++p->actionRequestTimer > 95)
                p->actionRequestTimer = 0;
        } else if ((u16)(p->actionRequestTimer - 1) <= 78) {
            source = (u16 *)(gPaletteBankData + p->actionRequestHold * 32);
            if ((u16)(p->actionRequestTimer - 33) <= 14)
                p->actionRequestTimer = 48;
            if (p->actionRequestTimer <= 32) {
                weight = p->actionRequestTimer;
                p->actionRequestTimer = weight - 1;
            } else {
                weight = 80 - p->actionRequestTimer;
                if (++p->actionRequestTimer > 79)
                    p->actionRequestTimer = 0;
            }
            Player_BlendVisualPalette(p, source, weight, 32 - weight, 5);
        } else {
            p->actionRequestHold = 0;
            p->actionRequestTimer = 0;
            if (!p->unk419)
                p->animation.palette = p->basePalette;
            else
                p->visualObject->palette = p->basePalette;
        }
    } else {
        const u16 *source;
        p->actionRequestTimer = 0;
        if (p->actionEighteenDuration > 31) {
            source = (u16 *)(gPaletteBankData + p->actionEighteenParameter * 32);
            if (!p->unk419) {
                for (i = 0; i < 16; i++) {
                    if (i == 5 || i == 6 || i == 13)
                        p->workPalette[i] = p->basePalette[i];
                    else
                        p->workPalette[i] = *source;
                    source++;
                }
                p->animation.palette = p->workPalette;
            } else {
                for (i = 0; i < 16; i++)
                    p->workPalette[i] = *source++;
                p->visualObject->palette = p->workPalette;
            }
        } else {
            source = (u16 *)(gPaletteBankData + p->actionEighteenParameter * 32);
            weight = p->actionEighteenDuration;
            Player_BlendVisualPalette(p, source, weight, 32 - weight, 5);
        }
        p->actionEighteenDuration--;
    }
}

// confidence=low: alternate overlay ramp, pulse and fade modes.

/* The animated sprite keeps three colors from its base palette. */
#define PLAYER_APPLY_PALETTE_BANK(player, bank)                                                    \
    ({                                                                                             \
        const u16 *colors = (const u16 *)(gPaletteBankData + (bank) * 32);                         \
        s32 i;                                                                                     \
        if (!(player)->unk419) {                                                                   \
            for (i = 0; i < 16; i++) {                                                             \
                if (i == 5 || i == 6 || i == 13)                                                   \
                    (player)->workPalette[i] = (player)->basePalette[i];                           \
                else                                                                               \
                    (player)->workPalette[i] = *colors;                                            \
                colors++;                                                                          \
            }                                                                                      \
            (player)->animation.palette = (player)->workPalette;                                   \
        } else {                                                                                   \
            for (i = 0; i < 16; i++)                                                               \
                (player)->workPalette[i] = *colors++;                                              \
            (player)->visualObject->palette = (player)->workPalette;                               \
        }                                                                                          \
    })

void Player_UpdateAlternateVisualPalette(struct Player *p, u32 requestedMode)
{
    s32 intensity;
    s32 weight;
    if (p->actionVariant != p->baseActionVariant) {
        p->baseActionVariant = p->actionVariant;
        Player_LoadVisualParameters(p);
    }
    intensity = Player_GetVisualEffectFlags(p);
    if ((s16)p->savedSpriteResource != requestedMode || p->unkAC6[0] != intensity) {
        p->savedSpriteResource = requestedMode;
        p->unkAC6[0] = intensity;
        PaletteFade_ApplyBrightenedPalette(p);
    }
    if (p->visualEffectMode == 1) {
        p->actionRequestTimer = 0;
        if (p->actionEighteenDuration > 31) {
            PLAYER_APPLY_PALETTE_BANK(p, p->actionEighteenParameter);
        } else {
            const u16 *source = (const u16 *)(gPaletteBankData + p->actionEighteenParameter * 32);
            weight = p->actionEighteenDuration;
            Player_BlendVisualPalette(p, source, weight, 32 - weight, 5);
            p->actionEighteenDuration++;
        }
    } else if (p->visualEffectMode == 2) {
        const u16 *source;
        p->actionRequestTimer = 0;
        source = (const u16 *)(gPaletteBankData + p->actionEighteenParameter * 32);
        weight = Player_GetPalettePulseWeight(&p->actionEighteenDuration);
        Player_BlendVisualPalette(p, source, weight, 32 - weight, 5);
        if (++p->actionEighteenDuration > 95)
            p->actionEighteenDuration = 0;
    } else if (p->actionEighteenDuration) {
        p->actionRequestTimer = 0;
        if (p->actionEighteenDuration > 31) {
            PLAYER_APPLY_PALETTE_BANK(p, p->actionEighteenParameter);
        } else {
            const u16 *source = (const u16 *)(gPaletteBankData + p->actionEighteenParameter * 32);
            weight = p->actionEighteenDuration;
            Player_BlendVisualPalette(p, source, weight, 32 - weight, 5);
        }
        p->actionEighteenDuration--;
    } else if ((u16)(p->actionRequestTimer - 1) <= 78) {
        const u16 *source = (const u16 *)(gPaletteBankData + p->actionRequestHold * 32);
        if ((u16)(p->actionRequestTimer - 33) <= 14)
            p->actionRequestTimer = 48;
        if (p->actionRequestTimer <= 32) {
            weight = p->actionRequestTimer;
            p->actionRequestTimer = weight - 1;
        } else {
            weight = 80 - p->actionRequestTimer;
            if (++p->actionRequestTimer > 79)
                p->actionRequestTimer = 0;
        }
        Player_BlendVisualPalette(p, source, weight, 32 - weight, 5);
    } else {
        p->actionRequestTimer = 0;
        if (!p->unk419)
            p->animation.palette = p->basePalette;
        else
            p->visualObject->palette = p->basePalette;
    }
}

void Player_SelectSpriteResource(struct Player *p)
{
    if (p->slot == 0) {
        p->baseSpriteResource = 0x2A;
    } else {
        p->baseSpriteResource = 0x35;
    }
}

void Player_InitVisualResources(void *);

void Player_UpdateVisualPalette(struct Player *, u32);

/* Each crossover item has a palette. Wearing two or more hides the
 * individual palette unless all four pieces activate the complete set. */
void Player_InitVisualResources(void *actor)
{
    struct Player *p = actor;
    s32 single;
    s32 count;
    switch (p->actionMode) {
        case 0:
            single = 1;
            count = 0;
            if (Player_TestEquipmentFlag(p, EQUIPMENT_HALVE_DAMAGE))
                count++;
            if (Player_TestEquipmentFlag(p, EQUIPMENT_TOMAHAWK_PALETTE))
                count++;
            if (Player_TestEquipmentFlag(p, EQUIPMENT_GUARD_STATUS))
                count++;
            if (Player_TestEquipmentFlag(p, EQUIPMENT_BLUES_PALETTE))
                count++;
            if (count > 1)
                single = 0;
            if (Player_TestEquipmentFlag(p, EQUIPMENT_CROSSOVER_SET))
                p->menuStatusValues[0] = 0x179;
            else if (Player_TestEquipmentFlag(p, EQUIPMENT_HALVE_DAMAGE) && single == 1)
                p->menuStatusValues[0] = 0x178;
            else if (Player_TestEquipmentFlag(p, EQUIPMENT_TOMAHAWK_PALETTE) && single == 1)
                p->menuStatusValues[0] = 0x177;
            else if (Player_TestEquipmentFlag(p, EQUIPMENT_GUARD_STATUS) && single == 1)
                p->menuStatusValues[0] = 0x176;
            else if (Player_TestEquipmentFlag(p, EQUIPMENT_BLUES_PALETTE) && single == 1)
                p->menuStatusValues[0] = 0x175;
            else
                p->menuStatusValues[0] = 0x2A;
            break;
        case 1:
            p->menuStatusValues[0] = 0x33;
            break;
        case 2:
            p->menuStatusValues[0] = 0x39;
            break;
        case 6:
            p->menuStatusValues[0] = 0x34;
            break;
        default:
            return;
    }
    p->menuStatusValues[1] = 0x16E;
    p->menuStatusValues[2] = 0x2D;
    p->menuStatusValues[3] = 0x170;
    p->menuStatusValues[4] = 0x171;
    p->menuStatusValues[5] = 0x2C;
    p->menuStatusValues[6] = 0x2E;
    p->menuStatusValues[7] = 0x2B;
}

void Player_InitVisualState(struct Player *p)
{
    Player_SelectSpriteResource(p);
    Player_InitVisualResources(p);
    p->savedSpriteResource = 0xFFFF;
    p->baseActionVariant = 0xFF;
    p->animation.paletteBank = p->baseSpriteResource;
    p->animation.palette = p->basePalette;
    p->visualObject->resource = p->baseSpriteResource;
    p->visualObject->palette = p->basePalette;
    Player_UpdateVisualPalette(p, 0);
}

void EffectGroup_FadeFirstActive(void *);
void EffectGroup_SpawnPart(void *, s32, struct ContactPosition *, struct ContactPosition *,
                           struct ContactPosition *, s32, s32);

void SceneActor_StartRandomizedEffect(struct Player *);

void SceneActor_StartRandomizedEffect(struct Player *p)
{
    struct ContactPosition position, velocity, scale;
    struct ContactPosition *source;
    const u16 *random;
    if (p->movementModifierKind == 1) {
        EffectGroup_FadeFirstActive(&p->effectGroup);
    } else {
        if (p->movementModifierKind == 2)
            Sound_PlaySong(0x134);
        else if (p->movementModifierKind == 3)
            Sound_PlaySong(0x134);
        source = p->visualPosition;
        position.x = source->x;
        position.y = source->y + 128;
        position.z = source->z;
        random = gRandomTable;
        velocity.x = (randomWith(random) & 15) - 7;
        velocity.y = (randomWith(random) & 31) - 16;
        velocity.z = (randomWith(random) & 15) - 7;
        scale.x = 5;
        scale.y = 10;
        scale.z = 5;
        EffectGroup_SpawnPart(&p->effectGroup, 3, &position, &velocity, &scale, 40, 40);
    }
}

void Player_EmitQueuedEffects(struct Player *p)
{
    u8 count = p->movementModifierActive;
    if (count) {
        s32 i;
        for (i = count; i != 0; i--)
            SceneActor_StartRandomizedEffect(p);
    }
}

void EffectGroup_Reset(u8 *);

void Player_FlushQueuedEffects(struct Player *p)
{
    if (p->movementModifierKind == 1) {
        EffectGroup_Reset(&p->effectGroup);
    } else {
        u8 count = p->movementModifierActive;
        if (count) {
            s32 i;
            for (i = count; i != 0; i--)
                SceneActor_StartRandomizedEffect(p);
        }
    }
}

s32 EffectGroup_Spawn(void *, s32, s32, struct ContactPosition *);

// confidence=low: queues a randomized status particle and its sound cue.
void Player_QueueStatusEffect(struct Player *p, s32 a)
{
    struct ContactPosition v;
    if (p->movementModifierActive) {
        if (p->movementModifierKind != a) {
            if (p->movementModifierKind == 3)
                return;
            Player_FlushQueuedEffects(p);
        }
    }
    if (!p->movementModifierActive) {
        p->savedEffectTick = p->facingChangeEffects;
        p->terrainDamageTimer = 0;
    }

    if (p->actionMode == 3) {
        const u16 *t = gRandomTable;
        v.x = (randomWith(t) & 7) - 3;
        v.y = (randomWith(t) & 7) - 5;
        v.z = 0;
    } else if (p->actionMode == 4) {
        const u16 *t = gRandomTable;
        v.x = (randomWith(t) & 7) - 3;
        v.y = (randomWith(t) & 7) - 3;
        v.z = 0;
    } else {
        const u16 *t = gRandomTable;
        v.x = (randomWith(t) & 15) - 7;
        v.y = -(randomWith(t) & 31);
        v.z = 0;
    }
    if (EffectGroup_Spawn(&p->effectGroup, a, 0xE10, &v) >= 0) {
        if (p->movementModifierKind == 1)
            Sound_PlaySong(0x191);
        else if (p->movementModifierKind == 2) {
            p->pendingDamage += 10;
            Sound_PlaySong(0x133);
        } else if (p->movementModifierKind == 3)
            Sound_PlaySong(0x133);
    }
    p->scriptStatus[0] = 0;
}

s32 Player_GetEffectTickDelta(struct Player *p)
{
    s32 r = p->facingChangeEffects;
    r -= p->savedEffectTick;
    r += 0x100;
    return r & 0xFF;
}

#define SceneActor_GetEffectElapsedTicks Player_GetEffectTickDelta

static u8 sSceneActorEffectThresholds[] = {3, 4, 6, 0};

void SceneActor_StartRandomizedEffect(struct Player *);

s32 Player_GetEffectTickDelta(struct Player *);

s32 SceneActor_SelectEffectDisplayMode(struct Player *p, s32 mode)
{
    s32 original = mode;
    if (p->movementModifierActive) {
        if (p->kind & 1) {
            if (Player_GetEffectTickDelta(p) >=
                sSceneActorEffectThresholds[p->movementModifierKind - 1]) {
                SceneActor_StartRandomizedEffect(p);
                p->savedEffectTick = p->facingChangeEffects;
            }
        }
        if (p->movementModifierActive) {
            if (p->movementModifierKind == 1)
                mode = 3;
            else if (p->movementModifierKind == 2)
                mode = 4;
            else if (p->movementModifierKind == 3)
                mode = 5;
        }
    }
    if (p->movementSpeedReduction)
        mode = 7;
    if (mode == original) {
        if (p->visualFlashTimer) {
            if (((u16)p->visualFlashTimer >> 2) & 1)
                mode = p->savedVisualMode;
            p->visualFlashTimer--;
        }
    } else {
        p->savedVisualMode = mode;
        p->visualFlashTimer = 64;
    }
    return mode;
}

void Player_EmitQueuedEffects(struct Player *);
s32 Mod(s32, s32);
static inline int Player_NextStatusRandom(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(const u16 *)(offset + (u32)gRandomTable);
}

void Player_StartStatusTimer(struct Player *p, u32 kind, u32 duration)
{
    switch (kind) {
        case 0:
            if (p->movementModifierActive && p->movementModifierKind != 3)
                Player_EmitQueuedEffects(p);
            break;
        case 1:
            if (Player_TestEquipmentFlag(p, EQUIPMENT_GUARD_STATUS))
                break;
            if (!p->scriptStatus[kind]) {
                gPlayerSavedMenuOption =
                    ((s8)p->catalogSavedOption + (Mod(Player_NextStatusRandom(), 7) + 1)) & 7;
                p->catalogSavedOption = gPlayerSavedMenuOption;
                Sound_PlaySong(0x138);
            }
            break;
        default:
            return;
    }
    p->scriptStatus[kind] = duration;
}

void Player_ClearStateTimer(struct Player *p, s32 idx)
{
    p->scriptStatus[idx] = 0;
    if (idx == 1) {
        u16 v = gGameState->values08[4];
        p->catalogSavedOption = v;
    }
}

void PaletteLevels_Configure(s32, s32, s32, void *, void *, void *);
void Player_NotifyActionCategories(struct Player *);
// confidence=low: chooses visual modes while consuming timed status effects.
s32 Player_SelectTimedVisualMode(struct Player *p, s32 mode)
{
    s32 *resource;
    s32 i;
    if (p->actionMode == PLAYER_MODE_DARK_TRANCE || p->actionMode == PLAYER_MODE_SOL_TRANCE ||
        Player_TestEquipmentFlag(p, EQUIPMENT_GUARD_STATUS))
        *(s32 *)(p->timedEventSlot * 4 + (u8 *)gGameState + 0x628) = 0;
    {
        u32 slot = p->timedEventSlot;
        void *state = gGameState;
        resource = (s32 *)(slot * 4 + (u32)state + 0x628);
    }
    if (*resource > 0) {
        if (p->kind & 1) {
            if (*resource <= gGameState->sunLevel)
                *resource = 0;
            else
                *resource -= gGameState->sunLevel;
        }
        mode = 6;
        p->contactFlashTimer = 64;
    } else {
        if (p->contactFlashTimer) {
            if ((p->contactFlashTimer >> 2) & 1)
                mode = 6;
            --p->contactFlashTimer;
        }
    }
    for (i = 0; i <= 1; i++) {
        switch (i) {
            case 0:
                if (p->actionMode == PLAYER_MODE_DARK_TRANCE ||
                    p->actionMode == PLAYER_MODE_SOL_TRANCE) {
                    p->scriptStatus[0] = 0;
                    p->scriptFlashTimer = 0;
                } else if (p->scriptStatus[0]) {
                    if (p->kind & 1) {
                        p->scriptStatus[0]--;
                        if ((p->inputKeys->held & 0xF0) || p->state == 2)
                            PaletteLevels_Configure(2, 1, 30, p->effectModes, p->effectCounters,
                                                    p->effectLimits);
                    }
                    mode = 2;
                    p->scriptFlashTimer = 64;
                } else {
                    if (p->scriptFlashTimer) {
                        if ((p->scriptFlashTimer >> 2) & 1)
                            mode = 2;
                        --p->scriptFlashTimer;
                    }
                }
                break;
            case 1:
                if (p->actionMode == PLAYER_MODE_DARK_TRANCE ||
                    p->actionMode == PLAYER_MODE_SOL_TRANCE ||
                    Player_TestEquipmentFlag(p, EQUIPMENT_GUARD_STATUS)) {
                    if (p->scriptStatus[i]) {
                        Player_NotifyActionCategories(p);
                        p->catalogSavedOption = gGameState->values08[4];
                    }
                    p->scriptStatus[i] = 0;
                } else if (p->scriptStatus[i] && (p->kind & 1)) {
                    if (--p->scriptStatus[i] == 0)
                        p->catalogSavedOption = gGameState->values08[4];
                }
                break;
        }
    }
    return mode;
}

s32 Player_SelectFlashingVisualMode(struct Player *p, s32 mode)
{
    if (!p->movementRequestScale)
        return mode;
    if ((--p->movementRequestScale >> 2) & 1)
        return p->movementRequestParameter;
    return mode;
}

static inline void Player_SetVisualStatusBits(u32 *flags, u32 mask)
{
    u32 m = mask;
    *flags |= m;
}
static inline void Player_DecayVisualSlowdown(struct Player *p)
{
    if (p->visualSlowdownTimer != 0) {
        if (p->unk4E1[0] != 0) {
            Sound_PlaySong(0x336);
            p->unk4E1[0] = 0;
        }
        p->visualSlowdownTimer -= 1;
        if (p->visualSlowdownTimer == 0) {
            p->animation.flags &= ~2;
            p->animation.scaleX = 0x40;
            p->animation.scaleY = 0x40;
        } else {
            s32 speed;
            p->animation.flags |= 2;
            speed = 0x40 - (p->visualSlowdownTimer >> 1);
            p->animation.scaleX = speed;
            p->animation.scaleY = speed;
        }
    }
}
// confidence=low: applies visual status flags and ramps the paired speed scales.

void Player_UpdateStatusVisuals(void *actor)
{
    struct Player *p = actor;
    if (p->active) {
        if (p->sceneMode == 5) {
            if (p->visualSlowdownTimer < 64) {
                if (p->visualSlowdownTimer == 0) {
                    Sound_PlaySong(0x1EE);
                    p->unk4E1[0] = 1;
                }
                ++p->visualSlowdownTimer;
            }
            p->animation.flags |= 2;
            {
                s32 speed = 64 - (p->visualSlowdownTimer >> 1);
                p->animation.scaleX = speed;
                p->animation.scaleY = speed;
            }
            Player_SetVisualStatusBits(&p->statusFlags, 0x50000);
        } else {
            Player_DecayVisualSlowdown(p);
        }
        if (p->sceneMode == 6 || Player_TestEquipmentFlag(p, EQUIPMENT_INVISIBLE)) {
            p->animation.flags |= 0x200;
            Player_SetVisualStatusBits(&p->statusFlags, 0x20000);
        } else {
            p->animation.flags &= ~0x200;
        }
        if (p->kind & 1)
            --p->active;
    } else {
        Player_DecayVisualSlowdown(p);
        if (Player_TestEquipmentFlag(p, EQUIPMENT_INVISIBLE)) {
            p->animation.flags |= 0x200;
            Player_SetVisualStatusBits(&p->statusFlags, 0x20000);
        } else {
            p->animation.flags &= ~0x200;
        }
    }
}

void Player_AdvanceEffectTick(struct Player *p)
{
    if (p->inputKeys->pressed & 0xF3) {
        p->facingChangeEffects++;
    }
}

#define SceneActor_AdvanceEffectTick Player_AdvanceEffectTick

void Player_UpdateStatusVisuals(void *);

void Player_AdvanceEffectTick(struct Player *);

s32 Player_SelectTimedVisualMode(struct Player *, s32);

s32 SceneActor_SelectEffectDisplayMode(struct Player *, s32);

s32 Player_SelectFlashingVisualMode(struct Player *, s32);

void Player_UpdateAlternateVisualPalette(struct Player *, u32);

void Player_UpdateTimedEffect(void *);

void Player_UpdateOrbitingEffect(void *);

void Player_UpdateDirectionalEffectPair(void *);

void ConvergingEffects_UpdateParticles(void *);

void *ActorAttachment_UpdateFromDescriptor(void *, void *, int, int, void *, int, int, int);

void SceneActor_UpdateVisualEffects(struct Player *p)
{
    s32 mode;
    Player_UpdateStatusVisuals(p);
    Player_AdvanceEffectTick(p);
    mode = Player_SelectTimedVisualMode(p, 0);
    mode = SceneActor_SelectEffectDisplayMode(p, mode);
    mode = Player_SelectFlashingVisualMode(p, mode);
    if (p->kind == 2 && p->state != 10 && p->state != 11)
        Player_UpdateAlternateVisualPalette(p, mode);
    else
        Player_UpdateVisualPalette(p, mode);
    Player_UpdateTimedEffect(p);
    Player_UpdateOrbitingEffect(p);
    Player_UpdateDirectionalEffectPair(p);
    ConvergingEffects_UpdateParticles(p);
    {
        void **callback = &p->directionalEffectCallback;
        void *context = p->directionalEffect;
        Callback_InvokeActor(context, *callback);
    }
    if (p->scriptedAttachmentCounter) {
        if (--p->scriptedAttachmentCounter == 0)
            p->scriptedAttachment = ActorAttachment_UpdateFromDescriptor(
                p->scriptedAttachment, &p->body, p->scriptedAttachmentDescriptor, 127, 0, 0, 0, 80);
    }
    if (p->state == 38 || p->state == 12) {
        p->effectPosition.x = p->secondaryAnimation.position.x + p->effectOffsetX;
        p->effectPosition.y = p->secondaryAnimation.position.y + p->effectOffsetY;
        p->effectPosition.z = p->secondaryAnimation.position.z + p->effectOffsetZ;
    } else {
        p->effectPosition.x = p->body.position.x + p->effectOffsetX;
        p->effectPosition.y = p->body.position.y + p->effectOffsetY;
        p->effectPosition.z = p->body.position.z + p->effectOffsetZ;
    }
}

void SceneActorEffects_DestroyGroup(void *);

void Shadow_Destroy(void *);

void ConvergingEffects_RemoveSprites(void *);

void DirectionalSpriteEffect_RemoveSprite(void *);

void Player_DestroyEffects(struct Player *p)
{
    SceneActorEffects_DestroyGroup(&p->effectGroup);
    Shadow_Destroy(p->shadow);
    Effect_Remove(&p->timedEffect);
    Effect_Remove(&p->directionalPair[0]);
    Effect_Remove(&p->directionalPair[1]);
    Effect_Remove(&p->orbitingEffect);
    ConvergingEffects_RemoveSprites(p);
    DirectionalSpriteEffect_RemoveSprite(p);
}

/* Player_GetEffectIntensity: Returns the global signed value also used to pace inward particle emission; intensity interpretation tentative */

void SceneActorEffects_InitGroup(void *, void *, s32, s32, s32);
void Shadow_Initialize(void *, void *, s32);
void *SceneParticlePool_EnsureSingleton(void);
void Player_InitTimedEffect(void *);
void Player_InitDirectionalEffectPair(void *);
void Player_InitOrbitingEffect(void *);
void ConvergingEffects_InitSprites(void *);
void DirectionalSpriteEffect_InitSprite(void *);

void Player_InitEffects(struct Player *p)
{
    if (p->unk419 == 1)
        SceneActorEffects_InitGroup(&p->effectGroup, &p->colliderPosition, 0, 0, 1);
    else
        SceneActorEffects_InitGroup(&p->effectGroup, &p->animation.position, 0, 0, 1);
    p->effectPosition = p->animation.position;
    p->effectOffsetX = 0;
    p->effectOffsetY = 0;
    p->effectOffsetZ = 0;
    Shadow_Initialize(p->shadow, &p->effectPosition, 0);
    SceneParticlePool_EnsureSingleton();
    if (Player_IsActiveInSceneMode(p, 5)) {
        p->visualSlowdownTimer = 64;
        p->unk4E1[0] = 1;
    }
    Player_InitVisualState(p);
    Player_InitTimedEffect(p);
    Player_InitDirectionalEffectPair(p);
    Player_InitOrbitingEffect(p);
    ConvergingEffects_InitSprites(p);
    DirectionalSpriteEffect_InitSprite(p);
    p->effectModes[0] = 4;
    p->effectModes[1] = 4;
    p->effectModes[2] = 4;
    p->effectModes[3] = 4;
    p->effectCounters[0] = 0;
    p->effectCounters[1] = 0;
    p->effectCounters[2] = 0;
    p->effectCounters[3] = 0;
    p->effectLimits[0] = 4;
    p->effectLimits[1] = 4;
    p->effectLimits[2] = 4;
    p->effectLimits[3] = 4;
    p->unkAF0 = 0;
    p->movementRequestTarget.x = 0;
    p->movementRequestTarget.y = 0;
    p->movementRequestTarget.z = 0;
    gPlayerBackgroundState = 0;
    gPlayerBackgroundMode = 0;
    gPlayerDirectionLatch = 1;
    gForceDirectionMode = 1;
    gPlayerEffectPendingCount = 0;
    p->controlSlot = -1;
}

s16 Player_GetEffectIntensity(void)
{
    return gGameState->sunLevel;
}

s32 Div(s32, s32);

s32 Player_GetStateModifierBonus(struct Player *p)
{
    s32 i;
    for (i = 0; i <= 1; i++) {
        if (p->scriptStatus[i])
            return 10;
    }
    if (*(p->timedEventSlot + gGameState->counters628))
        return 10;
    if (p->movementModifierActive)
        return 10;
    return 0;
}
s32 Player_IsActionBlocked(struct Player *);
s32 Player_GetBlockedActionBonus(struct Player *p)
{
    if (Player_IsActionBlocked(p))
        return 10;
    return 0;
}
s32 Player_GetStatAModifierBonus(struct Player *p)
{
    return p->derivedStats[0] >> 3;
}
s32 Player_GetStatBModifierBonus(struct Player *p)
{
    return p->derivedStats[1] >> 3;
}
s32 Player_GetEnergyRatioModifier(struct Player *p)
{
    return Div(p->energy * 10, p->maxEnergy);
}
s32 Player_GetLifeRatioModifier(void)
{
    return Div(gGameState->life * 10, gGameState->lifeMax);
}

s32 Player_ModifyValueByMissingLife(struct PlayerStatModifierContext *unused, s32 n)
{
    s32 a = Div(n, 4);
    s16 v1 = gGameState->lifeMax;
    s32 b = Div(v1 - gGameState->life, v1);
    return a + n * b;
}

s32 Player_ModifyValueByRemainingLife(struct PlayerStatModifierContext *unused, s32 n)
{
    s32 a = Div(n, 10);
    s32 b = Div(n, 2);
    s16 v1 = gGameState->lifeMax;
    s32 c = Div(v1 - gGameState->life, v1);
    return n + a - b * c;
}

s32 Player_ModifyValueByEquipmentLevel(struct PlayerStatModifierContext *context, s32 n)
{
    const struct ShopActionDefinition *item = Equipment_GetDefinition(context->actionKind);
    s32 powerPerLevel = Div(Div(n, 2), 100 - item->requiredLevel);
    s32 levelDifference = gGameState->level - item->requiredLevel;

    return n - levelDifference * powerPerLevel;
}

static inline u32 PlayerModifier_TestTargetFlags(const struct PlayerModifierTarget *target,
                                                 u32 mask)
{
    return target->flags & mask;
}

static inline s32 LimitTargetBonus(s32 value)
{
    if (value > 10)
        value = 10;
    return value;
}
s32 Player_GetScaledTargetFlagBonus(s32 unused0, s32 unused1, struct PlayerModifierTarget *target)
{
    if (PlayerModifier_TestTargetFlags(target, 0x80))
        return LimitTargetBonus(gGameState->targetFlagBonuses[0] >> 6);
    else if ((target->flags & 0x100))
        return LimitTargetBonus(gGameState->targetFlagBonuses[1] >> 6);
    else if ((target->flags & 0x200))
        return LimitTargetBonus(gGameState->targetFlagBonuses[2] >> 6);
    else if ((target->flags & 0x400))
        return LimitTargetBonus(gGameState->targetFlagBonuses[3] >> 6);
    else if ((target->flags & 0x800))
        return LimitTargetBonus(gGameState->targetFlagBonuses[4] >> 6);
    return 0;
}

s32 Mod(s32, s32);

s32 Player_RollModifierBonus(void)
{
    if (Mod(Player_NextStatusRandom(), 100) <= 10)
        return 10;
    return 0;
}

s32 Player_GetTargetFlag7Bonus(s32 unused0, s32 unused1, struct PlayerModifierTarget *p)
{
    if (PlayerModifier_TestTargetFlags(p, 0x80)) {
        return 10;
    }
    return 0;
}

s32 Player_GetTargetFlag8Bonus(s32 unused0, s32 unused1, struct PlayerModifierTarget *p)
{
    if (PlayerModifier_TestTargetFlags(p, 0x100)) {
        return 10;
    }
    return 0;
}

s32 Player_GetTargetFlag9Bonus(s32 unused0, s32 unused1, struct PlayerModifierTarget *p)
{
    if (PlayerModifier_TestTargetFlags(p, 0x200)) {
        return 10;
    }
    return 0;
}

s32 Player_GetTargetFlag10Bonus(s32 unused0, s32 unused1, struct PlayerModifierTarget *p)
{
    if (PlayerModifier_TestTargetFlags(p, 0x400)) {
        return 10;
    }
    return 0;
}

s32 Player_GetTargetFlag11Bonus(s32 unused0, s32 unused1, struct PlayerModifierTarget *p)
{
    if (PlayerModifier_TestTargetFlags(p, 0x800)) {
        return 10;
    }
    return 0;
}

s32 Player_OnWeaponHitApplySol(struct Player *p)
{
    p->actionVariant = 1;
    return 1;
}

s32 Player_OnWeaponHitApplyFlame(struct Player *p)
{
    p->actionVariant = 3;
    return 4;
}

s32 Player_OnWeaponHitApplyFrost(struct Player *p)
{
    p->actionVariant = 4;
    return 8;
}

s32 Player_OnWeaponHitApplyCloud(struct Player *p)
{
    p->actionVariant = 5;
    return 16;
}

s32 Player_OnWeaponHitApplyEarth(struct Player *p)
{
    p->actionVariant = 6;
    return 32;
}

s32 Player_RollWeaponHitElementEffect(void)
{
    if (Mod(Player_NextStatusRandom(), 100) <= 10)
        return 0x1000;
    return 0;
}

s32 Player_RollFirstWeaponHitStatusLow(void)
{
    if (Mod(Player_NextStatusRandom(), 100) <= 10)
        return 0x40000;
    return 0;
}

s32 Player_RollFirstWeaponHitStatusHigh(void)
{
    if (Mod(Player_NextStatusRandom(), 100) <= 20)
        return 0x40000;
    return 0;
}

s32 Player_RollSecondWeaponHitStatusLow(void)
{
    if (Mod(Player_NextStatusRandom(), 100) <= 10)
        return 0x80000;
    return 0;
}

s32 Player_RollSecondWeaponHitStatusHigh(void)
{
    if (Mod(Player_NextStatusRandom(), 100) <= 20)
        return 0x80000;
    return 0;
}

#define Player_AddStatA Player_IncreaseLifeTowardLimit

#define Player_SubtractStatA Player_SubtractLifeNonlethal

#define Player_AddStatB Player_AddEnergy

#define Player_SubtractStatB Player_SubtractEnergy

void Player_IncreaseLifeTowardLimit(struct Player *, s32);

void Player_SubtractLifeNonlethal(struct Player *, s32);

void Player_AddEnergy(struct Player *, s32);

void Player_SubtractEnergy(struct Player *, s32);

void Player_ApplyPeriodicStatChanges(struct Player *p)
{
    s32 amount;
    if (p->kind == 1) {
        if (Player_TestEquipmentFlag(p, EQUIPMENT_REGEN_LIFE)) {
            amount = Div(p->maxLife, 100);
            if (amount <= 0)
                amount = 1;
            Player_IncreaseLifeTowardLimit(p, amount);
        }
        if (Player_TestEquipmentFlag(p, EQUIPMENT_LOSE_LIFE)) {
            amount = Div(p->maxLife, 100);
            if (amount <= 0)
                amount = 1;
            Player_SubtractLifeNonlethal(p, amount);
        }
        if (Player_TestEquipmentFlag(p, EQUIPMENT_REGEN_ENERGY)) {
            amount = Div(p->maxEnergy, 100);
            if (amount <= 0)
                amount = 1;
            Player_AddEnergy(p, amount);
        }
        if (Player_TestEquipmentFlag(p, EQUIPMENT_LOSE_ENERGY)) {
            amount = Div(p->maxEnergy, 100);
            if (amount <= 0)
                amount = 1;
            Player_SubtractEnergy(p, amount);
        }
    }
}

static inline void ClearFlag(struct Player *p, u32 index)
{
    if (!p)
        return;
    if (index > 63)
        p->actionStateFlags &= ~(1u << (index - 64));
    else if (index > 31)
        p->actionFlags &= ~(1u << (index - 32));
    else
        p->statBonusFlags &= ~(1u << index);
}

static inline void SetEquipmentFlag(struct Player *p, u32 index)
{
    if (!p)
        return;
    if (index > 63)
        p->actionStateFlags |= 1u << (index - 64);
    else if (index > 31)
        p->actionFlags |= 1u << (index - 32);
    else
        p->statBonusFlags |= 1u << index;
}

void Player_SubtractResistance(struct Player *, s32, s32);

void Player_BuildActionModifiers(struct Player *p, struct PlayerStatModifierContext *context,
                                 const struct PlayerActionDescriptor *descriptor)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        context->statModifierCallbacks[i] = NULL;
        if (p) {
            p->flagCallbacks[i] = NULL;
            p->contactCostCallbacks[i] = NULL;
        }
    }
    if (p) {
        s32 bit;
        for (bit = 0; bit <= 6; bit++)
            ClearFlag(p, bit);
    }
    context->savedActionIndex = 0;
    for (i = 0; i <= 1; i++) {
        switch (descriptor->modifiers[i].kind) {
            case 1:
                context->unknownD1 = 0;
                context->savedActionIndex = 17;
                break;
            case 2:
                if (p)
                    context->statModifierCallbacks[i] = Player_ModifyValueByMissingLife;
                break;
            case 3:
                if (p)
                    context->statModifierCallbacks[i] = Player_ModifyValueByRemainingLife;
                break;
            case 4:
                if (p)
                    p->flagCallbacks[i] = Player_OnWeaponHitApplySol;
                break;
            case 5:
                if (p)
                    p->flagCallbacks[i] = Player_OnWeaponHitApplyFlame;
                break;
            case 6:
                if (p)
                    p->flagCallbacks[i] = Player_OnWeaponHitApplyFrost;
                break;
            case 7:
                if (p)
                    p->flagCallbacks[i] = Player_OnWeaponHitApplyCloud;
                break;
            case 8:
                if (p)
                    p->flagCallbacks[i] = Player_OnWeaponHitApplyEarth;
                break;
            case 9:
                if (p)
                    p->flagCallbacks[i] = Player_RollFirstWeaponHitStatusLow;
                context->savedActionIndex = 12;
                break;
            case 10:
                if (p)
                    p->flagCallbacks[i] = Player_RollFirstWeaponHitStatusHigh;
                context->savedActionIndex = 12;
                break;
            case 11:
                if (p)
                    p->flagCallbacks[i] = Player_RollSecondWeaponHitStatusLow;
                context->savedActionIndex = 11;
                break;
            case 12:
                if (p)
                    p->flagCallbacks[i] = Player_RollSecondWeaponHitStatusHigh;
                context->savedActionIndex = 11;
                break;
            case 13:
                SetEquipmentFlag(p, EQUIPMENT_REGEN_LIFE);
                context->savedActionIndex = 13;
                break;
            case 14:
                SetEquipmentFlag(p, EQUIPMENT_LOSE_LIFE);
                context->savedActionIndex = 15;
                break;
            case 15:
                SetEquipmentFlag(p, EQUIPMENT_REGEN_ENERGY);
                context->savedActionIndex = 14;
                break;
            case 16:
                SetEquipmentFlag(p, EQUIPMENT_LOSE_ENERGY);
                break;
            case 17:
                context->statModifierCallbacks[i] = Player_ModifyValueByEquipmentLevel;
                break;
            case 18:
                Player_SubtractResistance(p, 1, 1);
                break;
            case 19:
                Player_SubtractResistance(p, 2, 1);
                break;
            case 20:
                Player_SubtractResistance(p, 3, 1);
                break;
            case 21:
                Player_SubtractResistance(p, 4, 1);
                break;
            case 22:
                Player_SubtractResistance(p, 5, 1);
                break;
        }
    }
}

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void Player_AccumulateContactCost(void);
// confidence=low: configures the action collider for the active descriptor or alternate mode.
void Player_ConfigureActionCollider(struct Player *p)
{
    struct ContactPosition size, offset;
    s32 category;
    struct ContactCollider *collider = &p->statModifierContext.attackCollider;
    if (p->actionMode != PLAYER_MODE_SABATA) {
        switch (p->statModifierContext.statBOverrideEnabled) {
            case 0:
                size.x = 90;
                size.y = 50;
                size.z = 90;
                offset.x = 0;
                offset.y = -25;
                offset.z = 0;
                category = 1;
                p->statModifierContext.actionTimer = 32;
                p->statModifierContext.contactParameter = 10;
                break;
            case 4:
                size.x = 60;
                size.y = 50;
                size.z = 60;
                offset.x = 0;
                offset.y = -25;
                offset.z = 0;
                category = 16;
                p->statModifierContext.actionTimer = 32;
                p->statModifierContext.contactParameter = 20;
                p->actionRequest.latched = 0;
                break;
            default:
                return;
        }
        Collider_Init(collider, 0, 0x2101, 0, (u16)(1 << p->body.mode), &size, &offset);
        Collider_SetAttackProperties(collider, p->statModifierContext.actionPhase,
                                     p->statModifierContext.actionTimer, category, 0,
                                     p->statModifierContext.contactParameter);
        Collider_SetCallback(collider, Player_AccumulateContactCost, p);
    } else {
        size.x = 170;
        size.y = 50;
        size.z = 170;
        offset.x = 0;
        offset.y = -20;
        offset.z = 0;
        Collider_Init(collider, 0, 0x2101, 0, (u16)(1 << p->body.mode), &size, &offset);
        Collider_SetAttackProperties(collider, 20, 50, 16, 2, 20);
        Collider_SetCallback(collider, 0, p);
    }
}

void Player_SetWeaponInstance(struct Player *p, struct PlayerActionEntry *entry)
{
    p->statModifierContext.actionEntry = entry;
}

#define Player_SetActionEntry Player_SetWeaponInstance

extern const struct PlayerActionDescriptor gEquipmentDefinitions[];

void Player_SetWeaponInstance(struct Player *, struct PlayerActionEntry *);

void ItemDescriptor_Reset(void *);

void ActionRecord_CopyFromEntry(void *, void *);

void Player_ConfigureActionCollider(struct Player *);

void Player_UpdateAttachedAttackCharge(void);

void Player_UpdateWeaponCueCombo(void);

void Player_EnterState(struct Player *, s32, s32);

void VariantSprite_SelectAnimation(void *, u32);

void Player_BeginDescriptorAction(struct Player *p, struct PlayerActionEntry *entry)
{
    struct PlayerActionDescriptor descriptor;
    if (p->actionMode != PLAYER_MODE_SABATA) {
        Player_SetWeaponInstance(p, entry);
        if (p->statModifierContext.actionEntry == NULL)
            ItemDescriptor_Reset(&descriptor);
        else
            ActionRecord_CopyFromEntry(p->statModifierContext.actionEntry, &descriptor);
    } else {
        p->statModifierContext.actionEntry = NULL;
        descriptor = gEquipmentDefinitions[47];
    }
    p->statModifierContext.actionKind = descriptor.kind;
    p->statModifierContext.statBOverrideEnabled = 0;
    p->statModifierContext.actionDuration = descriptor.duration;
    p->statModifierContext.actionPhase = Player_GetEquipmentValue(&descriptor);
    Player_BuildActionModifiers(p, &p->statModifierContext, &descriptor);
    if (p->statModifierContext.actionKind == 0x30)
        p->actionCallback = Player_UpdateAttachedAttackCharge;
    else
        p->actionCallback = Player_UpdateWeaponCueCombo;
    p->actionResetCounter = 0;
    Player_ConfigureActionCollider(p);
    if (p->state == 3)
        Player_EnterState(p, 0, 0);
    if (p->statModifierContext.actionKind != 0x30)
        VariantSprite_SelectAnimation(
            p->actionDisplay,
            gEquipmentDefinitions[p->statModifierContext.actionKind].displaySelection);
}

extern const struct PlayerIndexedAction gSpecialAttackEntries[];

void Player_UpdateSelectedSpinAttack(void);

void Player_UpdateSustainedSpinAttack(void);

void Player_UpdateAttachedChargeTiers(void);

void Player_UpdateSelectedAttackCharge(void);

void Player_BeginIndexedAction(struct Player *p, s32 action)
{
    s32 index = action - 1;
    const struct PlayerIndexedAction *descriptor;
    s32 i;
    if (p) {
        for (i = 0; i <= 6; i++)
            ClearFlag(p, i);
    }
    if (p->actionMode != PLAYER_MODE_SABATA)
        descriptor = &gSpecialAttackEntries[index];
    else
        descriptor = &gSpecialAttackEntries[index];
    p->statModifierContext.actionKind = action;
    p->statModifierContext.actionDuration = descriptor->duration;
    p->statModifierContext.statBOverrideEnabled = 4;
    if (p->actionMode == PLAYER_MODE_SABATA)
        p->actionCallback = Player_UpdateSelectedSpinAttack;
    else if (p->statModifierContext.actionKind == 11)
        p->actionCallback = Player_UpdateSustainedSpinAttack;
    else if (p->statModifierContext.actionKind == 8)
        p->actionCallback = Player_UpdateAttachedChargeTiers;
    else
        p->actionCallback = Player_UpdateSelectedAttackCharge;
    Player_ConfigureActionCollider(p);
    if (p->state == 3)
        Player_EnterState(p, 0, 0);
}

void Player_SetWeaponMode(struct Player *p, u8 v)
{
    p->statModifierContext.statBOverrideMode = v;
}

void Hud_BeginModeSixCue(void);

void Player_BeginDescriptorAction(struct Player *, struct PlayerActionEntry *);

void Player_ApplySwordWear(struct Player *p)
{
    s32 cost;
    struct PlayerActionEntry *entry;
    struct ContactCollider *collider;
    struct ContactCollider *hit;

    if (p->actionMode == PLAYER_MODE_SABATA)
        return;
    collider = &p->statModifierContext.attackCollider;
    cost = collider->cost;
    if (cost <= 0)
        return;
    if (!p->statModifierContext.statBOverrideEnabled &&
        p->statModifierContext.actionEntry->kind != 0x30 &&
        p->statModifierContext.actionEntry->kind != 0x2F) {
        if (Player_TestEquipmentFlag(p, EQUIPMENT_POWER_WRIST))
            cost *= 2;
        if (Player_TestEquipmentFlag(p, EQUIPMENT_HALVE_CHARGE_COST) ||
            Player_TestEquipmentFlag(p, EQUIPMENT_BUCKLER))
            cost >>= 1;
        if (cost <= 0)
            cost = 1;
        entry = p->statModifierContext.actionEntry;
        if (entry->remainingCharge != 0) {
            if (entry->remainingCharge <= cost) {
                entry->remainingCharge = 0;
                Hud_BeginModeSixCue();
                Player_BeginDescriptorAction(p, p->statModifierContext.actionEntry);
            } else {
                entry->remainingCharge -= cost;
            }
        }
    }
    hit = &p->statModifierContext.attackCollider;
    hit->cost = 0;
}

void Player_RefreshEquipmentWithOptions(struct Player *p, s32 unused, s32 flag);

s32 GameState_HasEquippedAccessory(u32);
void Player_AddResistance(struct Player *, s32, s32);
void Player_SubtractResistance(struct Player *, s32, s32);
void Player_InitVisualResources(void *);
void Collider_SetContactMode(void *, u32);

static inline void ReverseResistance(struct Player *p, u32 index)
{
    s32 value = p->cueDefenses[index] - 4;
    if (value < 0)
        value = -value;
    p->cueDefenses[index] = value + 4;
}

/* Rebuild the effects of equipped accessories. The menu can preview an
 * alternate accessory in its own slot without changing the inventory. */
void PlayerAction_RefreshFlagState(struct Player *p, struct EquipmentFlagState *state,
                                   s32 alternate)
{
    s32 i;
    const struct AccessoryDefinition *override;
    state->collisionFlags = 0;
    for (i = 0; i < 3; i++)
        state->bonus[i] = 0;
    if (p) {
        s32 bit;
        for (bit = 7; bit <= 67; bit++)
            ClearFlag(p, bit);
    }
    if (p && (p->actionMode == PLAYER_MODE_SABATA || p->slot)) {
        Player_InitVisualResources(p);
        p->savedSpriteResource = -1;
        return;
    }
    if (alternate < 0)
        override = NULL;
    else
        override = GameState_GetAccessoryDefinition(alternate);
    for (i = 0; i <= 3; i++) {
        const struct AccessoryDefinition *item;
        s32 effect;
        if (override && i == override->slot)
            item = override;
        else {
            if (*(gGameState->equippedAccessorySlots + i) < 0)
                continue;
            item = GameState_GetAccessoryDefinition(
                Inventory_GetAccessoryId(*(gGameState->equippedAccessorySlots + i)));
        }
        for (effect = 0; effect <= 1; effect++) {
            u32 kind, amount;
            if (!effect) {
                kind = item->effects[0].kind;
                amount = item->effects[0].amount;
            } else {
                kind = item->effects[1].kind;
                amount = item->effects[1].amount;
            }
            switch (kind) {
                case 47:
                case 48:
                case 69:
                case 70:
                case 85:
                case 87:
                case 88:
                case 89:
                    break;
                case 1:
                    state->bonus[1] += amount;
                    break;
                case 2:
                    state->bonus[2] += amount;
                    break;
                case 3:
                    state->bonus[2] += amount;
                    state->bonus[0] += amount;
                    break;
                case 4:
                case 5:
                case 6:
                    state->bonus[0] += amount;
                    break;
                case 11:
                    SetEquipmentFlag(p, EQUIPMENT_REDUCE_DAMAGE);
                    break;
                case 7:
                    SetEquipmentFlag(p, EQUIPMENT_SPR_DEFENSE);
                    break;
                case 8:
                    SetEquipmentFlag(p, EQUIPMENT_DAY_DEFENSE);
                    break;
                case 9:
                    SetEquipmentFlag(p, EQUIPMENT_NIGHT_DEFENSE);
                    break;
                case 10:
                    SetEquipmentFlag(p, EQUIPMENT_SOLAR_DEFENSE);
                    break;
                case 12:
                    SetEquipmentFlag(p, EQUIPMENT_SPIKE_MAIL);
                    break;
                case 13:
                    SetEquipmentFlag(p, EQUIPMENT_HALVE_DAMAGE);
                    break;
                case 14:
                    SetEquipmentFlag(p, EQUIPMENT_LAVA_GUARD);
                    break;
                case 15:
                    SetEquipmentFlag(p, EQUIPMENT_SPR_ATTACK);
                    break;
                case 16:
                    SetEquipmentFlag(p, EQUIPMENT_VERTICAL_CUT);
                    break;
                case 17:
                    SetEquipmentFlag(p, EQUIPMENT_THRUST);
                    break;
                case 18:
                    SetEquipmentFlag(p, EQUIPMENT_TOMAHAWK_ATTACK);
                    SetEquipmentFlag(p, EQUIPMENT_TOMAHAWK_PALETTE);
                    break;
                case 19:
                    SetEquipmentFlag(p, EQUIPMENT_DAY_ATTACK);
                    break;
                case 20:
                    SetEquipmentFlag(p, EQUIPMENT_NIGHT_ATTACK);
                    break;
                case 21:
                    SetEquipmentFlag(p, EQUIPMENT_SOLAR_ATTACK);
                    break;
                case 22:
                    Player_AddResistance(p, 2, amount);
                    break;
                case 23:
                    Player_AddResistance(p, 3, amount);
                    break;
                case 24:
                    Player_AddResistance(p, 4, amount);
                    break;
                case 25:
                    Player_AddResistance(p, 5, amount);
                    break;
                case 26:
                    Player_SubtractResistance(p, 5, amount);
                    Player_SubtractResistance(p, 3, amount);
                    Player_SubtractResistance(p, 4, amount);
                    Player_SubtractResistance(p, 2, amount);
                    break;
                case 27:
                    SetEquipmentFlag(p, EQUIPMENT_SOLAR_GAUGE_BOOST);
                    break;
                case 28:
                    SetEquipmentFlag(p, EQUIPMENT_EXTRA_EXPERIENCE);
                    break;
                case 29:
                    SetEquipmentFlag(p, EQUIPMENT_SOLAR_FRUIT_BOOST);
                    break;
                case 30:
                    SetEquipmentFlag(p, EQUIPMENT_SPIRIT_BUG_BOOST);
                    break;
                case 31:
                    SetEquipmentFlag(p, EQUIPMENT_BUCKLER);
                    break;
                case 32:
                    SetEquipmentFlag(p, EQUIPMENT_FASTER_TRANCE);
                    break;
                case 33:
                    SetEquipmentFlag(p, 44);
                    break;
                case 34:
                    SetEquipmentFlag(p, EQUIPMENT_PREVENT_POISON);
                    break;
                case 35:
                    SetEquipmentFlag(p, EQUIPMENT_GUARD_STATUS);
                    break;
                case 36:
                    SetEquipmentFlag(p, EQUIPMENT_RAINCOAT);
                    break;
                case 37:
                    SetEquipmentFlag(p, EQUIPMENT_SILENT_STEPS);
                    break;
                case 38:
                    SetEquipmentFlag(p, EQUIPMENT_INVISIBLE);
                    break;
                case 39:
                    SetEquipmentFlag(p, EQUIPMENT_REVEAL_HIDDEN);
                    break;
                case 40:
                    SetEquipmentFlag(p, EQUIPMENT_BLUES_DASH);
                    SetEquipmentFlag(p, EQUIPMENT_BLUES_PALETTE);
                    break;
                case 41:
                    SetEquipmentFlag(p, EQUIPMENT_WINGED_BOOTS);
                    break;
                case 42:
                    SetEquipmentFlag(p, EQUIPMENT_HEAL_WHILE_MOVING);
                    break;
                case 43:
                    SetEquipmentFlag(p, 41);
                    break;
                case 44:
                    SetEquipmentFlag(p, EQUIPMENT_RESIST_WIND);
                    break;
                case 45:
                    SetEquipmentFlag(p, 21);
                    SetEquipmentFlag(p, 22);
                    break;
                case 46:
                    SetEquipmentFlag(p, EQUIPMENT_CROSSOVER_SET);
                    break;
                case 49:
                    state->bonus[2] -= amount;
                    break;
                case 50:
                    SetEquipmentFlag(p, 55);
                    break;
                case 51:
                    SetEquipmentFlag(p, EQUIPMENT_SOLAR_WEAKNESS);
                    break;
                case 52:
                    SetEquipmentFlag(p, EQUIPMENT_DAY_WEAKNESS);
                    break;
                case 53:
                    SetEquipmentFlag(p, EQUIPMENT_NIGHT_WEAKNESS);
                    break;
                case 54:
                    SetEquipmentFlag(p, EQUIPMENT_WEAK_DAY_ATTACK);
                    break;
                case 55:
                    SetEquipmentFlag(p, EQUIPMENT_WEAK_NIGHT_ATTACK);
                    break;
                case 56:
                    Player_SubtractResistance(p, 2, amount);
                    break;
                case 57:
                    Player_SubtractResistance(p, 3, amount);
                    break;
                case 58:
                    Player_SubtractResistance(p, 4, amount);
                    break;
                case 59:
                    Player_SubtractResistance(p, 5, amount);
                    break;
                case 60:
                    SetEquipmentFlag(p, EQUIPMENT_HALF_EXPERIENCE);
                    break;
                case 61:
                    SetEquipmentFlag(p, EQUIPMENT_POWER_WRIST);
                    break;
                case 62:
                    SetEquipmentFlag(p, EQUIPMENT_SLOWER_TRANCE);
                    break;
                case 63:
                    SetEquipmentFlag(p, EQUIPMENT_DRAIN_WHILE_MOVING);
                    break;
                case 64:
                    SetEquipmentFlag(p, EQUIPMENT_SLOW_WALK);
                    break;
                case 65:
                    SetEquipmentFlag(p, EQUIPMENT_EXTRA_ENERGY_COST);
                    break;
                case 66:
                    SetEquipmentFlag(p, EQUIPMENT_FASTER_SPOILAGE);
                    break;
                case 67:
                    SetEquipmentFlag(p, 23);
                    SetEquipmentFlag(p, 24);
                    break;
                case 68:
                    SetEquipmentFlag(p, EQUIPMENT_FUNNY_SHOES);
                    break;
                case 71:
                    /* Even as the second effect this uses the first amount. */
                    state->bonus[2] += item->effects[0].amount;
                    break;
                case 72:
                    state->collisionFlags = 1;
                    SetEquipmentFlag(p, 19);
                    break;
                case 73:
                    state->collisionFlags = 2;
                    break;
                case 74:
                    state->collisionFlags = 64;
                    break;
                case 75:
                    SetEquipmentFlag(p, EQUIPMENT_SOLAR_FRUIT_BOOST);
                    break;
                case 76:
                    SetEquipmentFlag(p, EQUIPMENT_RAINCOAT);
                    break;
                case 77:
                    SetEquipmentFlag(p, EQUIPMENT_SOLAR_GAUGE_BOOST);
                    break;
                case 78:
                    SetEquipmentFlag(p, 14);
                    break;
                case 79:
                    SetEquipmentFlag(p, 13);
                    break;
                case 80:
                    SetEquipmentFlag(p, 21);
                    break;
                case 81:
                    SetEquipmentFlag(p, 22);
                    break;
                case 82:
                    SetEquipmentFlag(p, 23);
                    break;
                case 83:
                    SetEquipmentFlag(p, 24);
                    break;
                case 84:
                    SetEquipmentFlag(p, 25);
                    break;
                /* Implemented but absent from the 48 stock accessories. */
                case 86:
                    SetEquipmentFlag(p, EQUIPMENT_LIFE_POWER);
                    break;
            }
        }
    }
    /* Colonel Helm, Blues Leg, Forte Mantle and Tomahawk Arm. */
    if (GameState_HasEquippedAccessory(ACCESSORY_COLONEL_HELM) &&
        GameState_HasEquippedAccessory(ACCESSORY_BLUES_LEG) &&
        GameState_HasEquippedAccessory(ACCESSORY_FORTE_MANTLE) &&
        GameState_HasEquippedAccessory(ACCESSORY_TOMAHAWK_ARM))
        SetEquipmentFlag(p, EQUIPMENT_CROSSOVER_SET);
    /* Faded Hat, Worn-Out Coat, Sweaty Gloves and Worn-Out Boots. */
    if (GameState_HasEquippedAccessory(ACCESSORY_FADED_HAT) &&
        GameState_HasEquippedAccessory(ACCESSORY_WORN_OUT_COAT) &&
        GameState_HasEquippedAccessory(ACCESSORY_SWEATY_GLOVES) &&
        GameState_HasEquippedAccessory(ACCESSORY_WORN_OUT_BOOTS))
        SetEquipmentFlag(p, EQUIPMENT_WORN_SET);
    /* Wolf Fang, Bat Wing, Undead Fingernail and Rat Tail. */
    if (GameState_HasEquippedAccessory(ACCESSORY_WOLF_FANG) &&
        GameState_HasEquippedAccessory(ACCESSORY_BAT_WING) &&
        GameState_HasEquippedAccessory(ACCESSORY_UNDEAD_FINGERNAIL) &&
        GameState_HasEquippedAccessory(ACCESSORY_RAT_TAIL)) {
        ClearFlag(p, EQUIPMENT_HALF_EXPERIENCE);
        SetEquipmentFlag(p, EQUIPMENT_EXTRA_EXPERIENCE);
        ReverseResistance(p, 5);
        ReverseResistance(p, 3);
        ReverseResistance(p, 4);
        ReverseResistance(p, 2);
        ClearFlag(p, EQUIPMENT_EXTRA_ENERGY_COST);
        SetEquipmentFlag(p, 44);
        ClearFlag(p, EQUIPMENT_DRAIN_WHILE_MOVING);
        SetEquipmentFlag(p, 41);
        SetEquipmentFlag(p, 47);
    }
    if (p) {
        Collider_SetContactMode(&p->collider, 64);
        Player_InitVisualResources(p);
        p->savedSpriteResource = -1;
    }
}

void Player_RefreshEquipment(struct Player *p, s32 q)
{
    Player_RefreshEquipmentWithOptions(p, q, -1);
}

void PlayerAction_RefreshFlagState(struct Player *, struct EquipmentFlagState *, s32);

void Player_RefreshStatsAndVitals(struct Player *);

void Player_RefreshEquipmentWithOptions(struct Player *p, s32 unused, s32 flag)
{
    PlayerAction_RefreshFlagState(p, &p->equipmentState, flag);
    Player_RefreshStatsAndVitals(p);
    p->movementStatTimer = 0;
}

void Player_InitEquipmentHook(void)
{
}

static u16 sActorParameterModeValues[] = {0x5,  0x5, 0xA, 0xA, 0xA, 0xA, 0x0, 0x64, 0xA,
                                          0x64, 0x0, 0x0, 0x0, 0x0, 0x0, 0xA, 0xA,  0xA};
static u16 sActorParameterModeValuesAlt[] = {0xA, 0, 5, 5, 5, 5, 0, 0, 0,
                                             0,   0, 1, 2, 2, 0, 0, 0, 0};

u32 ActorParameter_GetModeValue(s32 index)
{
    if (gEngineFlags & 0x1000)
        return sActorParameterModeValuesAlt[index];
    else
        return sActorParameterModeValues[index];
}

u32 ActorParameter_GetModeValue(s32);

s32 Player_GetEnchantmentEnergyCost(struct Player *p)
{
    s32 v;
    s32 pct;
    if (p->actionRequest.kind < 0)
        return 0;
    v = ActorParameter_GetModeValue(p->actionRequest.kind);
    pct = 100;
    if (p != 0 && Player_ReadStatusBits(&p->actionFlags, 0x1000))
        pct = 50;
    if (pct <= 99)
        v = Div(v * pct, 100);
    return v;
}

s32 Player_GetEnchantmentEnergyCost(struct Player *p);

s32 Player_CanAffordEnchantment(struct Player *p)
{
    s32 cost = Player_GetEnchantmentEnergyCost(p);

    if (p->energy >= cost)
        return TRUE;
    return FALSE;
}

void Player_SpendEnchantmentEnergy(struct Player *p)
{
    s32 cost = Player_GetEnchantmentEnergyCost(p);
    if (p->energy < cost)
        p->energy = 0;
    else
        p->energy -= cost;
}

s32 Player_IsEnchantmentAvailable(struct Player *unused, s32 kind)
{
    return 1;
}

s32 Player_CanAffordEnchantment(struct Player *);

s32 Player_GetUsableEnchantment(struct Player *p)
{
    if (p->actionRequest.latched != 0 && Player_CanAffordEnchantment(p) != 0 &&
        (u8)(p->statModifierContext.statBOverrideEnabled - 3) > 1)
        return p->actionRequest.kind;
    return -1;
}

s32 Player_HasRequiredEnergy(struct Player *p, s32 v)
{
    if (p->energy < v)
        return FALSE;
    return TRUE;
}

s32 Player_CanSpendSharedResource(struct Player *p, s32 v)
{
    if (*(gGameState->counters628 + p->timedEventSlot) <= 0 && gGameState->sunLevel >= v)
        return 1;
    return 0;
}

#define Player_IsActionRequestEnabled Player_IsEnchantmentAvailable

void PileTrap_Hide(void *);

s32 PileTrap_IsActive(void *);

// Preserved owner/request registers differ; one exit reloads the mode.

s32 Player_SelectRequestedActionMode(struct Player *p)
{
    struct PlayerActionRequest *request = &p->actionRequest;

    if (request->kind < 0 || !request->enabled || request->blocked)
        return p->state;
    if (p->state > 1)
        return p->state;
    switch (request->kind) {
        case 3:
            if (gEngineFlags & 0x1000)
                return p->state;
            return 19;
        case 2:
            if (p->actionRequestRestricted == 1) {
                Sound_PlaySong(0x192);
                return p->state;
            }
            if (gEngineFlags & 0x1000)
                return p->state;
            return 10;
        case 1:
            if (p->actionRequestRestricted == 1) {
                Sound_PlaySong(0x192);
                return p->state;
            }
            if (gEngineFlags & 0x1000)
                return p->state;
            return 11;
        case 0:
            if (p->actionMode == PLAYER_MODE_NORMAL || p->actionMode == PLAYER_MODE_SABATA)
                return 2;
            return p->state;
    }
    return p->state;
}

void Player_SetActionRequest(struct Player *p, s32 kind)
{
    struct PlayerActionRequest *request = &p->actionRequest;
    if (request->kind != kind) {
        if (request->latched) {
            request->latched = 0;
            p->actionVariant = 0;
        }
        request->kind = kind;
        ClearFlag(p, 68);
        if (kind == 3)
            SetEquipmentFlag(p, 68);
        else if (PileTrap_IsActive(p->actionRequestEffect))
            PileTrap_Hide(p->actionRequestEffect);
        if ((u8)request->kind > 5) {
            request->latched = 0;
            request->enabled = 0;
            request->duration = 0;
            p->actionRequestState = 0;
            if (p->actionRequestHold == 0)
                p->actionRequestTimer = 0;
        } else {
            request->enabled = Player_IsEnchantmentAvailable(p, request->kind);
            request->duration = ActorParameter_GetModeValue(request->kind);
            if (!request->enabled)
                return;
            request->latched = 0;
            p->actionRequestState = 0;
            if (p->actionRequestHold == 0)
                p->actionRequestTimer = 0;
        }
        p->actionVariant = p->baseActionVariant;
    }
}

s32 Player_GetSelectedAbility(struct Player *p)
{
    if (p->actionMode != PLAYER_MODE_SABATA)
        return GameState_SelectedEquipmentId(gGameState);
    gPlayerAbilityLatched = 0;
    if (gGameState->abilityVariant == 0)
        return 4;
    return 5;
}

void Player_InitActionRequest(struct Player *p)
{
    struct PlayerActionRequest *request = &p->actionRequest;
    if (gEngineFlags & 0x1000)
        request->kind = 0xFF;
    else
        request->kind = Player_GetSelectedAbility(p);
    ClearFlag(p, 68);
    if (request->kind == 3)
        SetEquipmentFlag(p, 68);
    if (request->kind < 0) {
        request->duration = 0;
        request->enabled = 0;
        request->latched = 0;
    } else {
        request->duration = ActorParameter_GetModeValue(request->kind);
        request->enabled = Player_IsEnchantmentAvailable(p, request->kind);
        request->latched = gPlayerAbilityLatched;
        if (!request->enabled)
            request->latched = 0;
    }
}

void Player_InitSlotFromScript(struct Player *p)
{
    s32 v;

    v = Script_SeekToKeyword(0x69);
    if (v != 0) {
        v = Script_GetValue();
    }
    p->slot = v;
}

void Player_ClearDirectionHistory(struct Player *p)
{
    s32 i;
    for (i = 0; i < 10; i++)
        p->directionHistory[i] = 0xFFFF;
}

void Player_InitEventProcedureFromScript(struct Player *p)
{
    if (Script_SeekToKeyword(0x52)) {
        p->eventProcedure = Script_GetValue();
    } else {
        p->eventProcedure = 0;
    }
}
