#include "global.h"
#include "bosses/count/count.h"
#include "bosses/state_actor_action_entry.h"
#include "system/game_state/game_state.h"
#include "player/player.h"
#include "engine/video/render.h"
#include "scene/collision/contact_sample_vector_layout.h"
#include "scene/collision/contact_position.h"
// Initializer called by Count_Create: reads Count script keywords, sets health, tuning, palettes, shadow, background flash, bats, contact pool and camer

/* confidence=low: Initialize the Count actor from script options and create its visual and contact objects. */

static const struct ContactPosition sBodyPositionOffset = {0, 0x2C0, 0};
void SceneActors_Register(void *, u32);
void SceneActors_Initialize(void *, u32, u32, void *, u32);
void SceneBody_SetPositionOffset(void *, const void *);
void AnimSprite_InitLinked(void *, void *, u32, u32, u32, u32, s32, const void *);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, s32, s32, s32);
void SceneActors_SetHealthLimits(void *, u32, u32, u32);
void SceneActorGraphics_InitializeBody(void *);
void SceneActorGraphics_InitializeOverlay(void *, u32);
void SceneActors_SetEventScripts(void *, u32, u32);
void ScaledShadow_Initialize(void *, void *, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void ScaledShadow_SetGraphic(void *, u32, u32);
void Math_SetMotionPosition(void *, void *);
void *BackgroundFlash_Create(s16, s16);
void *CountBats_Create(void);
void *ContactActorPool_Create(u32, u32, u32);
void CameraFollow_Initialize(void *, void *, void *, u32);
void SceneActors_SetDamageCallback(void *, void *, void *, u32);
void CpuSet(const void *, void *, u32);
void Count_ApplyPendingDamage(void);
void SceneActors_TryApplyRequestedState(void);
void SceneActorAnimation_UpdateDirectionalCallback(void);
void SceneActorAnimation_UpdateEightDirectionCallback(void);
void SceneActors_UpdateStationaryReaction(void);
void SceneActors_HandleDamageReaction(void);

int Count_InitFromScript(struct Count *count, u32 id)
{
    u8 **bank;
    u32 off;
    struct BossActor *base = &count->base;
    u32 actorType;
    s32 i, n;
    struct AnimSpriteResource *resource;
    u32 *dst;
    const u8 *palette;
    struct ContactSampleVector pos;
    struct ContactSampleVector pos2;
    s32 mode;
    u32 health;
    u32 facing;
    u8 initialDamageFlag;
    u32 enabledFlags;
    u32 *flags;
    u32 v;

    actorType = Script_GetKeywordValue('t', 0);
    if (actorType)
        return -1;
    SceneActors_Register(base, 0);
    count->fightKind = Script_GetKeywordValue('B', 0);
    base->locked = Script_GetKeywordValue('i', 0);
    n = Script_GetKeywordValue('P', 1);
    count->playerCount = n;
    i = 0;
    if (i < n) {
        u8 *playerCount = &count->playerCount;
        void **dst = (void **)base->players;
        /* Each entry advances one word and its position goes one word later, so a second player
         * would overwrite the first one's position: the base has room for one player. */
        do {
            if (gPlayers[i]) {
                dst[0] = gPlayers[i];
                dst[1] = &gPlayers[i]->position;
            } else {
                dst[0] = 0;
                dst[1] = 0;
            }
            dst++;
            i++;
        } while (i < *playerCount);
    }

    resource = ScriptProc_Start(0xCB05, 0xF761);
    if (!resource)
        return -1;
    count->animationResource = *resource;
    ResourceHeader_Relocate(&count->animationResource, resource);

    if (Script_SeekToKeyword('p')) {
        pos.x = Script_GetValue();
        pos.y = Script_GetValue();
        pos.z = Script_GetValue();
        facing = ((Script_GetValue() << 29) + 0xA0000000) >> 24;
    } else {
        const struct GameState *cfg = gGameState;
        pos.x = cfg->positionX;
        pos.y = cfg->positionY;
        pos.z = cfg->positionZ;
        facing = 0x40;
    }
    count->groundHeight = pos.y;

    if (Script_SeekToKeyword('r')) {
        pos2.x = Script_GetValue();
        pos2.y = Script_GetValue();
        pos2.z = Script_GetValue();
    } else {
        pos2.x = 0x600;
        pos2.y = 0x100;
        pos2.z = 0x600;
    }
    pos2.y = count->groundHeight;
    Math_SetMotionPosition(&count->motion, &pos2);

    if (Script_SeekToKeyword('s')) {
        health = Script_GetValue();
        count->contactPower = Script_GetValue();
        count->flashWindupFrames = Script_GetValue();
        count->hitThreshold = Script_GetValue();
    } else {
        health = 0x3E8;
        count->contactPower = 0x14;
        count->flashWindupFrames = 0x1A4;
        count->hitThreshold = 5;
    }

    if (Script_SeekToKeyword('a')) {
        count->attackWidth0 = Script_GetValue();
        count->attackHeight0 = Script_GetValue();
        count->attackDepth0 = Script_GetValue();
        count->attackWidth1 = Script_GetValue();
        count->attackHeight1 = Script_GetValue();
        count->attackDepth1 = Script_GetValue();
        count->grabHealthAmount = Script_GetValue();
        count->impactHazardResource = Script_GetValue();
        count->chargeShotPower = Script_GetValue();
        count->contactPoolResource = Script_GetValue();
        count->flashSourceA = Script_GetValue();
        count->flashSourceB = Script_GetValue();
    } else {
        count->attackWidth0 = 40;
        count->attackHeight0 = 50;
        count->attackDepth0 = 60;
        count->attackWidth1 = 90;
        count->attackHeight1 = 80;
        count->attackDepth1 = 60;
        count->grabHealthAmount = 60;
        count->impactHazardResource = 80;
        count->chargeShotPower = 50;
        count->contactPoolResource = 45;
        count->flashSourceA = 1;
        count->flashSourceB = 15;
    }

    SceneActors_Initialize(base, id, actorType, &pos, facing);
    SceneBody_SetPositionOffset(&base->body, &sBodyPositionOffset);
    AnimSprite_InitLinked(&count->animation, &count->animationResource, 0, 0, 2, 0, 60, &pos);

    SceneActors_StartUnmirroredAnimation(base, &count->animation, &count->animationResource, 5, 1, 0);

    if (base->locked) {
        mode = Script_GetKeywordValue('D', 0);
        switch (mode) {
            case 0:
                SceneActorState_StartAction((struct StateActor *)base, 2, 0, 1);
                SceneActorState_EnterAction((struct StateActor *)base, (void (*)(void *, int))SceneActorAnimation_UpdateDirectionalCallback, 1);
                break;
            case 1:
                SceneActorState_StartAction((struct StateActor *)base, 2, 0, 2);
                SceneActorState_EnterAction((struct StateActor *)base, (void (*)(void *, int))SceneActorAnimation_UpdateEightDirectionCallback, 2);
                break;
            case 2:
                SceneActorState_StartAction((struct StateActor *)base, 2, 0, 0);
                SceneActorState_EnterAction((struct StateActor *)base, (void (*)(void *, int))SceneActors_UpdateStationaryReaction, 26);
                break;
        }
    } else {
        SceneActorState_StartAction((struct StateActor *)base, 0, 0, 0);
        SceneActorState_EnterAction((struct StateActor *)base, (void (*)(void *, int))SceneActorAnimation_UpdateDirectionalCallback, 1);
    }

    BossActor_SetDamageHook(base, Count_ApplyPendingDamage);
    BossActor_SetRequestHook(base, SceneActors_TryApplyRequestedState);
    SceneActors_SetHealthLimits(base, health, health, count->contactPower);
    SceneActorGraphics_InitializeBody(count);
    SceneActorGraphics_InitializeOverlay(count, count->contactPower);

    if (Script_SeekToKeyword('c')) {
        u32 a = Script_GetValue();
        u32 b = Script_GetValue();
        SceneActors_SetEventScripts(base, a, b);
        count->guardBreakScript = Script_GetValue();
    } else {
        SceneActors_SetEventScripts(base, 0, 0);
        count->guardBreakScript = 0;
    }

    if (Script_SeekToKeyword('A')) {
        for (i = 0; i <= 3 && Script_GetPc(); i++) {
            base->eventArguments[i] = Script_GetValue();
        }
    }

    if (Script_SeekToKeyword('C')) {
        count->queuedFlashFrames = Script_GetValue();
        count->routeShotAmount = Script_GetValue();
        count->routeShotKind = Script_GetValue();
    } else {
        count->queuedFlashFrames = 0x258;
        count->routeShotAmount = 0x32;
        count->routeShotKind = 0x32;
    }
    count->flashTimer = 0;
    count->flashRequest = 0;

    if (Script_SeekToKeyword('f')) {
        count->travelShotPower = Script_GetValue();
        count->travelShotCost = Script_GetValue();
    } else {
        count->travelShotPower = 0x1E;
        count->travelShotCost = 0x1E;
    }

    count->contactStatHundredths = Script_GetKeywordValue('S', 0);
    count->formFlags = 0;
    initialDamageFlag = Script_GetKeywordValue('M', 1) != 0;
    count->formFlags = initialDamageFlag;
    enabledFlags = count->formFlags & COUNT_FORM_GUARDED;
    count->formFlags = Script_GetKeywordValue('T', 1) ? (2 | enabledFlags) : initialDamageFlag;
    flags = &count->formFlags;
    v = *flags;
    *flags = Script_GetKeywordValue('H', 0) ? (4 | v) : v;

    ScaledShadow_Initialize(&count->shadow, &count->animation.position, 0x40, 0x40, 0x40, 0x40, 0x1900, 1, 6,
                            1, 0);
    ScaledShadow_SetGraphic(&count->shadow, 0x1C1B, 7);

    bank = &gPaletteBankData;
    for (dst = (u32 *)count->paletteDefault, off = 0x66A0, i = 15; i >= 0;
         dst += 8, off += 0x20, i--) {
        palette = *bank + off;
        CpuSet(palette, dst, 0x04000008);
    }
    palette = gPaletteBankData + 0x6720;
    dst = (u32 *)count->paletteNormal;
    for (i = 0; i < 16; i++) {
        CpuSet(palette, dst, 0x04000008);
        dst += 8;
    }
    palette = gPaletteBankData + 0x6700;
    dst = (u32 *)count->paletteSpecial;
    for (i = 0; i < 16; i++) {
        CpuSet(palette, dst, 0x04000008);
        dst += 8;
    }

    count->animation.palette = count->paletteDefault;
    count->blend.mode = 0;
    count->blend.resource = 0x335;
    count->blend.amount = 0;
    count->blend.shift = 5;

    count->backgroundFlash = BackgroundFlash_Create(count->flashSourceA, count->flashSourceB);
    if (!count->backgroundFlash)
        return -1;
    count->bats = CountBats_Create();
    if (!count->bats)
        return -1;
    count->contactPool = ContactActorPool_Create(count->playerCount, count->contactPoolResource, 0x64);
    if (!count->contactPool)
        return -1;

    count->grabEnabled = 1;
    count->barrierCount = 4;
    CameraFollow_Initialize(&count->camera, base->playerPositions[0], &count->animation.position, 1);
    CameraTracking_SetRange(&count->camera, 0, 0x8C);
    SceneActors_SetDamageCallback(base, &count->hitCollider, SceneActors_HandleDamageReaction, 0);
    return 0;
}
