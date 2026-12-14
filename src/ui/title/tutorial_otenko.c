#include "debug.h"
#include "global.h"
#include "gba/io_reg.h"
#include "engine/video/display_sequence.h"
#include "ui/title/tutorial_otenko.h"
#include "ui/title/title_display.h"
#include "engine/video/display_sequence_step.h"
#include "engine/video/render.h"
#include "engine/input.h"
#include "engine/ram.h"
#include "scene/collision/scene_body_api.h"
#include "system/clock/sun_clock_state.h"
// Like TutorialOtenko_PaletteFade (sequence 11 with TutorialOtenkoPalette_BeginFade) but also disables the actor shadow on entry

// Provisional name: TutorialOtenkoPalette_BeginFade

void AnimData_SelectPaletteBank(void *, s32);

void TutorialOtenkoPalette_UpdateFade(struct TutorialOtenko *);

void TutorialOtenkoPalette_UpdateFadeAndNotify(struct TutorialOtenko *);

// Begin an actor palette transition; mode 2 also completes a waiting request.

void TutorialOtenkoPalette_BeginFade(struct TutorialOtenko *p)
{
    p->fadeStep = 0;
    p->fadeLength = 50;
    AnimData_SelectPaletteBank(p->figure.graphics.header, 344);
    p->savedPalette = p->figure.graphics.palette;
    p->figure.graphics.palette = p->fadeOutput;
    if (p->mode == 2)
        p->paletteFn = TutorialOtenkoPalette_UpdateFadeAndNotify;
    else
        p->paletteFn = TutorialOtenkoPalette_UpdateFade;
}

// Provisional name: TutorialOtenkoPalette_UpdateFade

s32 Div(s32, s32);

// Set the phase and flag the state change; a controller leaving mode 3 for mode 3 keeps
// its animation frame.
static inline void TutorialOtenko_EnterPhase(struct TutorialOtenko *otenko, u16 phase)
{
    otenko->phase = phase;
    if (otenko->oldMode == 3 && otenko->mode == 3) {
        otenko->savedFrame = otenko->figure.anim.index;
        otenko->savedTimer = otenko->figure.anim.elapsed;
    }
    {
        u8 one = 1;
        otenko->entryPending |= one;
    }
}

// Enter MODE at PHASE, keeping the previous mode, and flag the state change.
static inline void TutorialOtenko_SetState(struct TutorialOtenko *otenko, u32 mode, u16 phase)
{
    otenko->oldMode = otenko->mode;
    otenko->mode = mode;
    TutorialOtenko_EnterPhase(otenko, phase);
}

// Interpolate the actor palette over fifty updates, then restore its asset palette.

void TutorialOtenkoPalette_UpdateFade(struct TutorialOtenko *p)
{
    s32 i;
    struct RGB {
        s32 r : 8, g : 8, b : 8;
    } from, to, mixed;
    for (i = 0; i < 16; i++) {
        from.r = p->fadeFrom[i] & 31;
        from.g = (p->fadeFrom[i] >> 5) & 31;
        from.b = (p->fadeFrom[i] >> 10) & 31;
        to.r = p->fadeTo[i] & 31;
        to.g = (p->fadeTo[i] >> 5) & 31;
        to.b = (p->fadeTo[i] >> 10) & 31;
        mixed.r = Div((to.r - from.r) * p->fadeStep, p->fadeLength) + from.r;
        mixed.g = Div((to.g - from.g) * p->fadeStep, p->fadeLength) + from.g;
        mixed.b = Div((to.b - from.b) * p->fadeStep, p->fadeLength) + from.b;
        p->fadeOutput[i] = (mixed.b << 10) | (mixed.g << 5) | mixed.r;
    }
    if (++p->fadeStep > p->fadeLength) {
        p->paletteFn = 0;
        AnimData_SelectPaletteBank(p->figure.graphics.header, 344);
        p->figure.graphics.palette = p->savedPalette;
    }
}

// Provisional name: TutorialOtenkoPalette_UpdateFadeAndNotify

void Script_Call(u32, s32);

// Interpolate the actor palette over fifty updates, then restore its asset palette.

void TutorialOtenkoPalette_UpdateFadeAndNotify(struct TutorialOtenko *p)
{
    s32 i;
    struct RGB {
        s32 r : 8, g : 8, b : 8;
    } from, to, mixed;
    for (i = 0; i < 16; i++) {
        from.r = p->fadeFrom[i] & 31;
        from.g = (p->fadeFrom[i] >> 5) & 31;
        from.b = (p->fadeFrom[i] >> 10) & 31;
        to.r = p->fadeTo[i] & 31;
        to.g = (p->fadeTo[i] >> 5) & 31;
        to.b = (p->fadeTo[i] >> 10) & 31;
        mixed.r = Div((to.r - from.r) * p->fadeStep, p->fadeLength) + from.r;
        mixed.g = from.g + Div((to.g - from.g) * p->fadeStep, p->fadeLength);
        mixed.b = Div((to.b - from.b) * p->fadeStep, p->fadeLength) + from.b;
        p->fadeOutput[i] = (mixed.b << 10) | (mixed.g << 5) | mixed.r;
    }
    if (++p->fadeStep > p->fadeLength) {
        p->paletteFn = 0;
        AnimData_SelectPaletteBank(p->figure.graphics.header, 344);
        p->figure.graphics.palette = p->savedPalette;
        if (p->fadeScript) {
            u32 handle = p->fadeScript;
            p->fadeScript = 0;
            Script_Call(handle, 0);
        }
    }
}

// Provisional name: TutorialOtenkoPalette_BeginReverseFade

void TutorialOtenkoPalette_UpdateReverseFade(struct TutorialOtenko *);

// Begin the reverse palette transition and retain the normal asset palette.

void TutorialOtenkoPalette_BeginReverseFade(struct TutorialOtenko *p)
{
    const u16 *src;
    s32 i;
    p->fadeStep = 50;
    p->fadeLength = 50;
    AnimData_SelectPaletteBank(p->figure.graphics.header, 343);
    p->savedPalette = p->figure.graphics.palette;
    AnimData_SelectPaletteBank(p->figure.graphics.header, 344);
    src = p->figure.graphics.palette;
    for (i = 0; i < 16; i++)
        p->fadeOutput[i] = src[i];
    p->figure.graphics.palette = p->fadeOutput;
    p->paletteFn = TutorialOtenkoPalette_UpdateReverseFade;
}

// Provisional name: TutorialOtenkoPalette_UpdateReverseFade

// Interpolate the actor palette over fifty updates, then restore its asset palette.

void TutorialOtenkoPalette_UpdateReverseFade(struct TutorialOtenko *p)
{
    s32 i;
    struct RGB {
        s32 r : 8, g : 8, b : 8;
    } from, to, mixed;
    for (i = 0; i < 16; i++) {
        from.r = p->fadeFrom[i] & 31;
        from.g = (p->fadeFrom[i] >> 5) & 31;
        from.b = (p->fadeFrom[i] >> 10) & 31;
        to.r = p->fadeTo[i] & 31;
        to.g = (p->fadeTo[i] >> 5) & 31;
        to.b = (p->fadeTo[i] >> 10) & 31;
        mixed.r = Div((to.r - from.r) * p->fadeStep, p->fadeLength) + from.r;
        mixed.g = Div((to.g - from.g) * p->fadeStep, p->fadeLength) + from.g;
        mixed.b = Div((to.b - from.b) * p->fadeStep, p->fadeLength) + from.b;
        p->fadeOutput[i] = (mixed.b << 10) | (mixed.g << 5) | mixed.r;
    }
    if (--p->fadeStep < 0) {
        p->paletteFn = 0;
        AnimData_SelectPaletteBank(p->figure.graphics.header, 343);
        p->figure.graphics.palette = p->savedPalette;
        TutorialOtenko_SetState(p, 2, 13);
    }
}

// Provisional name: TutorialOtenko_ProjectAndClampToScreen

struct Vec {
    s16 x, y, z;
};

static inline s32 project(s32 input)
{
    s32 v = input * 3;
    return v >= 0 ? v >> 5 : -((-v) >> 5);
}

static inline void screen(struct Vec *dst, struct ContactPosition *src)
{
    s32 depth, height, y, z;
    s32 sx = src->x, sz = src->z;
    dst->x = project(sx - sz);
    depth = project(sx + sz);
    height = project(src->y);
    y = depth - height;
    z = depth + height;
    dst->x = dst->x - gCameraOrigin[0] + 120;
    dst->y = y - gCameraOrigin[1] + 80;
    dst->z = z - gCameraOrigin[2];
}

// Project the actor into screen space and clamp it to the visible display.

void TutorialOtenko_ProjectAndClampToScreen(struct TutorialOtenko *p)
{
    struct Vec pos;
    p->figure.sprite.flags |= DISPLAY_SPRITE_SCREEN_SPACE | DISPLAY_SPRITE_ALT_TILE_POOL;
    screen(&pos, &p->figure.sprite.position);
    if (pos.x > 240)
        pos.x = 240;
    else if (pos.x < 0)
        pos.x = 0;
    if (pos.y > 160)
        pos.y = 160;
    else if (pos.y < 0)
        pos.y = 0;
    p->figure.sprite.position.x = pos.x;
    p->figure.sprite.position.y = pos.y;
    p->figure.sprite.position.z = 0;
}

// Provisional name: TutorialOtenkoMarker_TryActivate

#include "system/game_state/game_state.h"
#include "player/player.h"

u8 Math_Atan2(s32, s32);

void TutorialOtenko_SetControlFlag(struct TutorialOtenko *);

void TutorialOtenko_StartJingle(struct TutorialOtenko *);

void TutorialOtenkoMarker_Release(struct TutorialOtenko *, struct TutorialOtenkoMarker *);

void TutorialOtenkoMarker_DelayAppearance(struct TutorialOtenko *, struct TutorialOtenkoMarker *);

/* Install the callback and mark its first frame for TutorialOtenkoMarker_TakeEntry. */
static inline void TutorialOtenkoMarker_SetCallback(struct TutorialOtenkoMarker *marker,
                                                    TutorialOtenkoMarkerFn callback)
{
    marker->state.callback = callback;
    {
        u8 one = 1;
        marker->state.control |= one;
    }
}

/* While MARKER is the nearest one in range, check it as TutorialOtenko_HighlightNearestMarker did
 * and activate it on A: run its start script and make Otenko appear on it. */
void TutorialOtenkoMarker_TryActivate(struct TutorialOtenko *p, struct TutorialOtenkoMarker *marker)
{
    s32 dx, dz, xOffset, zOffset, height;
    s8 facingFirst, facingSecond, facingThird;
    u8 angle;
    if (marker->state.index != p->nearestMarker)
        return;
    if (marker->state.orientation == 0) {
        xOffset = 0;
        zOffset = 128;
    } else {
        xOffset = 128;
        zOffset = 0;
    }
    dx = p->owner->position.x - marker->world.x - xOffset;
    dz = p->owner->position.z - marker->world.z - zOffset;
    if (dx * dx + dz * dz >= p->interactionRadius * p->interactionRadius)
        return;
    if (marker->state.orientation == 0) {
        facingFirst = 0;
        facingSecond = 6;
        facingThird = 7;
    } else {
        facingFirst = 0;
        facingSecond = 1;
        facingThird = 2;
    }
    angle = Math_Atan2(dx, dz) - 16;
    if (facingFirst != angle >> 5 && facingSecond != angle >> 5 && facingThird != angle >> 5)
        facingFirst = facingSecond = facingThird = -1;
    if (facingFirst != gGameState->savedHeading && facingSecond != gGameState->savedHeading &&
        facingThird != gGameState->savedHeading)
        return;
    height = marker->world.y - p->owner->position.y;
    if (height < 0)
        height = -height;
    if (height > 119)
        return;
    if (!(gPadState[0].pressed & A_BUTTON))
        return;
    if (gEnginePauseFlags & 4)
        return;
    if (p->owner->kind == 4)
        return;
    if (marker->startScript)
        Script_Call(marker->startScript, 0);
    p->figure.sprite.position.x = marker->sprite.position.x;
    p->figure.sprite.position.y = marker->sprite.position.y;
    p->figure.sprite.position.z = marker->sprite.position.z;
    p->completionScript = marker->completionScript;
    p->controlFlag = marker->state.controlFlag;
    if (marker->state.control & TUTORIAL_OTENKO_MARKER_SWITCH) {
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_MARKERS, 3);
        TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_Release);
        TutorialOtenko_SetControlFlag(p);
    } else {
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_MARKERS, 2);
        TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_DelayAppearance);
        TutorialOtenko_StartJingle(p);
    }
}

/* Find the nearest marker the player stands by and faces (the same tests as
 * TutorialOtenkoMarker_TryActivate), then fade its highlight palette up over ten frames and the
 * others' down. */
void TutorialOtenko_HighlightNearestMarker(struct TutorialOtenko *p)
{
    s32 i;
    struct TutorialOtenkoMarker *marker;
    s32 dx, dz, xOffset, zOffset, height;
    s8 facingFirst, facingSecond, facingThird;
    u8 angle;
    p->nearestMarker = -1;
    for (i = 0; i < 16; i++) {
        marker = &p->markers[i];
        marker->state.inRange = 0;
        if (marker->state.control & (TUTORIAL_OTENKO_MARKER_FREE | TUTORIAL_OTENKO_MARKER_GLOWING))
            continue;
        if (marker->state.orientation == 0) {
            xOffset = 0;
            zOffset = 128;
        } else {
            xOffset = 128;
            zOffset = 0;
        }
        dx = p->owner->position.x - marker->world.x - xOffset;
        dz = p->owner->position.z - marker->world.z - zOffset;
        if (dx * dx + dz * dz >= p->interactionRadius * p->interactionRadius)
            continue;
        if (marker->state.orientation == 0) {
            facingFirst = 0;
            facingSecond = 6;
            facingThird = 7;
        } else {
            facingFirst = 0;
            facingSecond = 1;
            facingThird = 2;
        }
        angle = Math_Atan2(dx, dz) - 16;
        if (facingFirst != angle >> 5 && facingSecond != angle >> 5 && facingThird != angle >> 5)
            facingFirst = facingSecond = facingThird = -1;
        if (facingFirst != gGameState->savedHeading && facingSecond != gGameState->savedHeading &&
            facingThird != gGameState->savedHeading)
            continue;
        height = marker->world.y - p->owner->position.y;
        if (height < 0)
            height = -height;
        if (height > 119)
            continue;
        marker->state.inRange = 1;
        marker->state.distanceSquared = dx * dx + dz * dz;
        if (p->nearestMarker == -1)
            p->nearestMarker = i;
        else if (marker->state.distanceSquared < p->markers[p->nearestMarker].state.distanceSquared)
            p->nearestMarker = i;
    }
    for (i = 0; i < 16; i++) {
        marker = &p->markers[i];
        if (i == p->nearestMarker) {
            u8 *highlight = &marker->state.highlight;
            if (++*highlight > 10) {
                AnimData_SelectPaletteBank(marker->graphics.header, marker->state.paletteBank);
                *highlight = 10;
            } else
                AnimData_SelectPaletteBank(marker->graphics.header, marker->state.paletteBank + 1);
        } else {
            u8 old = marker->state.highlight--;
            if (old == 0) {
                marker->state.highlight = 0;
                AnimData_SelectPaletteBank(marker->graphics.header, marker->state.paletteBank + 2);
            } else
                AnimData_SelectPaletteBank(marker->graphics.header, marker->state.paletteBank + 1);
        }
    }
}

void ScriptUtility_SetControlFlag(u8);

void TutorialOtenko_SetControlFlag(struct TutorialOtenko *p)
{
    ScriptUtility_SetControlFlag(p->controlFlag);
}

void TutorialOtenko_RestorePlayback(struct TutorialOtenko *p)
{
    p->figure.anim.index = p->savedFrame;
    p->figure.anim.elapsed = p->savedTimer;
}

void TutorialOtenko_WaitIdle(struct TutorialOtenko *);

static inline s32 absolute(s32 x)
{
    return x < 0 ? -x : x;
}

void TutorialOtenko_GrowToFullSize(struct TutorialOtenko *p)
{
    /* the sprite's scale bytes, which this struct names palette fields */
    s32 scaleX = (s8)p->figure.sprite.palette;
    s32 scaleY = (s8)p->figure.sprite.paletteVariant;
    scaleX += 2;
    scaleY += 2;
    if (scaleX > 127) {
        scaleY = 127;
        scaleX = 127;
        p->scaleFn = 0;
    }
    p->figure.sprite.palette = scaleX;
    p->figure.sprite.paletteVariant = scaleY;
}

/* Tentative role: arm the idle animation transition at its resting position. */

void TutorialOtenko_StartIdleWaitAtRest(struct TutorialOtenko *p)
{
    if (p->figure.sprite.position.x == TUTORIAL_OTENKO_REST_X && p->figure.sprite.position.z == 0 &&
        absolute(p->figure.sprite.position.y - TUTORIAL_OTENKO_REST_Y) <= 9) {
        p->timer = 0;
        p->idleFn = TutorialOtenko_WaitIdle;
        if (gSunClock.phase == SUN_PHASE_NIGHT || gSunClock.phase == SUN_PHASE_PRE_SUNRISE ||
            gSunClock.phase == SUN_PHASE_POST_SUNSET)
            p->idleDelay = TUTORIAL_OTENKO_NIGHT_IDLE_DELAY;
        else
            p->idleDelay = TUTORIAL_OTENKO_DAY_IDLE_DELAY;
        if (p->isDaytime && (s8)p->figure.sprite.palette != 127 && (p->figure.sprite.flags & 16))
            p->scaleFn = TutorialOtenko_GrowToFullSize;
    } else
        p->idleFn = 0;
}

void TutorialOtenko_DozeUntilInput(struct TutorialOtenko *);

/* The idle timeout tests held and pressed together in one word. */
static inline u32 Input_HeldOrPressed(void)
{
    return *(u32 *)&gPadState[0];
}

/* After the idle delay, remember the current phase so input can restore it. */
void TutorialOtenko_WaitIdle(struct TutorialOtenko *p)
{
    if (Input_HeldOrPressed()) {
        p->timer = 0;
        if (gSunClock.phase == SUN_PHASE_NIGHT || gSunClock.phase == SUN_PHASE_PRE_SUNRISE ||
            gSunClock.phase == SUN_PHASE_POST_SUNSET)
            p->idleDelay = TUTORIAL_OTENKO_NIGHT_IDLE_DELAY;
        else
            p->idleDelay = TUTORIAL_OTENKO_DAY_IDLE_DELAY;
    }
    if (++p->timer > p->idleDelay) {
        if (p->animationDone) {
            p->woken = 0;
            p->savedPhase = p->phase;
            TutorialOtenko_EnterPhase(p, 5);
            p->idleFn = TutorialOtenko_DozeUntilInput;
            p->figure.bobTimer = 0;
            p->restY = p->figure.sprite.position.y;
        }
    }
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void Anim_SetSequence(void *, u32, u32, u32, u32);

void ActorShadow_Disable(void *);

static inline u8 TakeApproachEntry(struct TutorialOtenko *p)
{
    s32 mask = 1;
    u32 flags = p->entryPending;
    if (flags & mask) {
        mask = ~mask;
        mask &= flags;
        p->entryPending = mask;
        p->animationDone = 0;
        return 1;
    }
    return 0;
}

void Sound_PlaySong(s32);

void ActorShadow_Enable(void *);

void TutorialOtenko_DozeUntilInput(struct TutorialOtenko *p)
{
    if (Input_HeldOrPressed()) {
        p->woken = 1;
        p->figure.bobTimer = 0;
    }
    if (p->woken && p->animationDone) {
        p->figure.sprite.position.y = p->restY - 1;
        p->timer = 0;
        p->idleFn = TutorialOtenko_WaitIdle;
        TutorialOtenko_SetState(p, 3, p->savedPhase);
    }
}

void Sound_PlaySong(s32);

void TutorialOtenko_StartJingleDelay(struct TutorialOtenko *);

void TutorialOtenko_StartJingle(struct TutorialOtenko *p)
{
    Sound_PlaySong(0x11E);
    p->soundFn = TutorialOtenko_StartJingleDelay;
}

void TutorialOtenko_UpdateJingleDelay(struct TutorialOtenko *);

void TutorialOtenko_StartJingleDelay(struct TutorialOtenko *p)
{
    p->jingleDelay = 12;
    p->soundFn = TutorialOtenko_UpdateJingleDelay;
}

/* Finish a delayed controller callback, selecting the time-of-day sound. */

void TutorialOtenko_UpdateJingleDelay(struct TutorialOtenko *p)
{
    if (--p->jingleDelay == 0) {
        p->soundFn = 0;
        if ((u8)(gSunClock.phase - SUN_PHASE_POST_SUNRISE) <=
            SUN_PHASE_PRE_SUNSET - SUN_PHASE_POST_SUNRISE)
            Sound_PlaySong(0x120);
        else
            SunClock_GetBaseHour();
    }
}

struct TutorialOtenko *TutorialOtenko_GetOrCreate(u32, u32);

void TutorialOtenko_SmileFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 1);
}

void TutorialOtenko_TalkFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 2);
}

void TutorialOtenko_GrinFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 3);
}

void TutorialOtenko_SternFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 4);
}

void TutorialOtenko_DozeFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 5);
}

void TutorialOtenko_WorryFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 6);
}

void TutorialOtenko_DismayFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 7);
}

void TutorialOtenko_SurpriseFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 8);
}

/* Script command: configure the singleton animation controller. */

s32 Script_SeekToKeyword(s32);

s32 Script_GetValue(void);

s32 Script_GetKeywordValue(s32, s32);

void TutorialOtenko_VanishFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0)
        return;
    otenko->releaseControl = Script_GetKeywordValue(0x70, 0);
    if (otenko->figure.sprite.flags & 1)
        return;
    TutorialOtenko_SetState(otenko, 3, 9);
}

/* TutorialOtenko_SetExpression: Requests and saves the supplied phase with special cases for playing sound and clearing control */

void ScriptUtility_ClearControlFlag(void);

void TutorialOtenko_SetExpression(u32 phase)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    if (phase == TUTORIAL_OTENKO_EXPRESSION_JINGLE) {
        Sound_PlaySong(288);
        return;
    }
    if (phase == TUTORIAL_OTENKO_EXPRESSION_RELEASE) {
        ScriptUtility_ClearControlFlag();
        return;
    }
    TutorialOtenko_SetState(otenko, 3, (u16)phase);
    otenko->savedPhase = otenko->phase;
}

/* TutorialOtenko_GrowFromScript: Ensures the controller exists and requests mode three phase ten with playback preservation */

void TutorialOtenko_GrowFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 10);
}

/* TutorialOtenko_ShrinkFromScript: Ensures the controller exists and requests mode three phase eleven with playback preservation */

void TutorialOtenko_ShrinkFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 11);
}

/* TutorialOtenko_FadeFromScript: Selects mode 3 phase 13 whose handler plays sequence 18 and invokes the completion script */

void TutorialOtenko_FadeFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 3, 13);
}

/* Script command: configure the singleton animation controller. */

void TutorialOtenko_WalkToFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    if (Script_SeekToKeyword(0x74)) {
        otenko->targetX = Script_GetValue();
        otenko->targetY = Script_GetValue() + 160;
        otenko->targetZ = Script_GetValue();
    } else {
        otenko->targetX = otenko->owner->position.x;
        otenko->targetY = otenko->owner->position.y + 160;
        otenko->targetZ = otenko->owner->position.z;
    }
    otenko->targetFacing = Script_GetKeywordValue(0x64, -1);
    otenko->completionScript = Script_GetKeywordValue(0x70, 0);
    TutorialOtenko_SetState(otenko, 2, 10);
}

/* Script command: configure the singleton animation controller. */

void TutorialOtenko_FlyToRestFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    otenko->flyVariant = Script_GetKeywordValue(0x75, 0);
    otenko->completionScript = Script_GetKeywordValue(0x70, 0);
    TutorialOtenko_ProjectAndClampToScreen(otenko);
    TutorialOtenko_SetState(otenko, 2, 8);
}

/* Script command: configure the singleton animation controller. */

void TutorialOtenko_FlyToFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    otenko->completionScript = Script_GetKeywordValue(0x70, 0);
    if (Script_SeekToKeyword(0x74)) {
        otenko->targetX = Script_GetValue();
        otenko->targetY = Script_GetValue();
    } else {
        otenko->targetY = 0;
        otenko->targetX = 0;
    }
    TutorialOtenko_SetState(otenko, 2, 9);
}

/* Script command: configure the singleton animation controller. */

void TutorialOtenko_HoverFacingFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    {
        u8 direction = Script_GetKeywordValue(0x64, 0);
        u32 flip = 0;
        direction &= 7;
        otenko->facing = direction;
        if (direction > 4) {
            direction = 8 - direction;
            flip = 1;
        }
        otenko->directionRow = direction;
        otenko->flip = flip;
    }
    Anim_SetSequence(&otenko->figure.anim, otenko->figure.animationTable, 0, otenko->directionRow, otenko->flip);
    TutorialOtenko_SetState(otenko, 2, 0);
}

void TutorialOtenko_PaletteFadeFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    TutorialOtenko_SetState(otenko, 2, 11);
    otenko->fadeScript = Script_GetKeywordValue(0x70, 0);
}

void TutorialOtenko_PaletteFadeBackFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    TutorialOtenko_SetState(otenko, 2, 12);
    otenko->fadeScript = Script_GetKeywordValue(0x70, 0);
}

void TutorialOtenko_HideFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 2, 7);
}

/* Script command: configure the singleton animation controller. */

void TutorialOtenko_GlowAtFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    if (Script_SeekToKeyword(0x70)) {
        otenko->figure.sprite.position.x = Script_GetValue();
        otenko->figure.sprite.position.y = Script_GetValue();
        otenko->figure.sprite.position.z = Script_GetValue();
    } else {
        otenko->figure.sprite.position.x = otenko->owner->position.x;
        otenko->figure.sprite.position.y = otenko->owner->position.y + 160;
        otenko->figure.sprite.position.z = otenko->owner->position.z;
    }
    TutorialOtenko_SetState(otenko, 2, 14);
}

void TutorialOtenko_BurstFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, 2, 15);
}

struct TutorialOtenko *TutorialOtenko_GetOrCreate(u32, u32);

u8 TutorialOtenko_GetFacingFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return 0;
    }
    return otenko->facing;
}

void TutorialOtenko_SetPriorityFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    otenko->figure.sprite.priority = Script_GetKeywordValue(0x70, 0);
}

void TutorialOtenko_SetMirroredFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (otenko == 0)
            return;
    }
    otenko->mirrored = Script_GetKeywordValue(0x72, 0);
}

/* The callback of a marker no script has placed. */
void TutorialOtenkoMarker_Idle(struct TutorialOtenko *p, struct TutorialOtenkoMarker *marker)
{
}

/* Consume the marker's TUTORIAL_OTENKO_MARKER_ENTERED bit: true on a callback's first frame. */
static inline u8 TutorialOtenkoMarker_TakeEntry(struct TutorialOtenkoMarker *marker)
{
    union DisplaySequenceControl control;
    s32 mask = 1;
    control.raw = marker->state.control;
    if (control.raw & mask) {
        marker->state.control = control.raw & ~mask;
        return 1;
    }
    return 0;
}

/* Show the marker and wait for the player to activate it. */
void TutorialOtenkoMarker_WaitForPlayer(struct TutorialOtenko *input,
                                        struct TutorialOtenkoMarker *marker)
{
    struct TutorialOtenko *p = input;
    if (TutorialOtenkoMarker_TakeEntry(marker))
        marker->sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
    TutorialOtenkoMarker_TryActivate(p, marker);
}

/* Activated: wait ten frames (the jingle), then make Otenko appear above the marker. */
void TutorialOtenkoMarker_DelayAppearance(struct TutorialOtenko *input,
                                          struct TutorialOtenkoMarker *marker)
{
    struct TutorialOtenko *p = input;
    if (TutorialOtenkoMarker_TakeEntry(marker)) {
        p->timer = 10;
        if (gSunClock.phase != SUN_PHASE_NIGHT && gSunClock.phase != SUN_PHASE_PRE_SUNRISE &&
            gSunClock.phase != SUN_PHASE_POST_SUNSET)
            p->isDaytime = 1;
        else
            p->isDaytime = 0;
        p->flyVariant = marker->state.flyVariant;
    }
    if (--p->timer == -1) {
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_MOTION,
                                TUTORIAL_OTENKO_MOTION_APPEAR_AT_MARKER_QUIETLY);
    }
}

/* A switch marker was activated: run Otenko's completion script and wait again. */
void TutorialOtenkoMarker_Release(struct TutorialOtenko *input,
                                  struct TutorialOtenkoMarker *marker)
{
    struct TutorialOtenko *p = input;
    if (TutorialOtenkoMarker_TakeEntry(marker)) {
        if (p->completionScript) {
            u32 script = p->completionScript;
            p->completionScript = 0;
            Script_Call(script, 0);
        }
        TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_WaitForPlayer);
    }
}

/* A glowing marker (type 1): show it in its third palette; it never activates. */
void TutorialOtenkoMarker_Glow(struct TutorialOtenko *p, struct TutorialOtenkoMarker *marker)
{
    if (TutorialOtenkoMarker_TakeEntry(marker)) {
        AnimData_SelectPaletteBank(marker->graphics.header, marker->state.paletteBank + 2);
        marker->sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
    }
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

static inline u8 take(struct TutorialOtenko *p)
{
    s32 mask = 1;
    u32 flags = p->entryPending;
    if (flags & mask) {
        mask = ~mask;
        mask &= flags;
        p->entryPending = mask;
        p->animationDone = 0;
        return 1;
    }
    return 0;
}

/* Bob up and down with the animation: every fourth frame move y by bobStep, which follows the
 * animation frame (down on frames 0 and 3 of each four, up on 1 and 2). In screen space the step
 * is one pixel (measured: y swings 138-142 in the title demo), in the field eight units. */
static inline void TutorialOtenko_Bob(struct TutorialOtenko *p, struct TutorialOtenkoFigure *figure)
{
    if (!(p->figure.bobTimer++ & 3)) {

        switch ((int)(p->figure.anim.index & 3)) {
            case 0:
            case 3:
                if (figure->sprite.flags & DISPLAY_SPRITE_SCREEN_SPACE)
                    figure->bobStep = 1;
                else
                    figure->bobStep = -8;
                break;
            case 1:
            case 2:
                if (figure->sprite.flags & DISPLAY_SPRITE_SCREEN_SPACE)
                    figure->bobStep = -1;
                else
                    figure->bobStep = 8;
                break;
        }
        figure->sprite.position.y += figure->bobStep;
    }
}

void TutorialOtenko_Hover(struct TutorialOtenko *p)
{
    take(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_AppearInField(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 1;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 1, 0, p->entranceMirrored);
        p->figure.sprite.flags &= ~1;
        p->figure.sprite.flags &= ~16;
        p->figure.sprite.flags &= ~32;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        p->figure.sprite.position.y += 160;
        p->bodyPosition.y = p->figure.sprite.position.y;
        Sound_PlaySong(286);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, 343);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone) {
        ActorShadow_Enable(p->figure.shadow);
        TutorialOtenko_EnterPhase(p, 0);
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 0, 4, 0);
        if (p->completionScript) {
            u32 h = p->completionScript;
            p->completionScript = 0;
            Script_Call(h, 0);
        }
    }
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_AppearOnScreen(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->targetX = TUTORIAL_OTENKO_REST_X;
        p->targetY = TUTORIAL_OTENKO_REST_Y;
        p->targetZ = 0;
        p->animation = 1;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 1, 0, p->entranceMirrored);
        p->figure.sprite.flags &= ~1;
        p->figure.sprite.flags |= DISPLAY_SPRITE_SCREEN_SPACE | DISPLAY_SPRITE_ALT_TILE_POOL;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        ActorShadow_Disable(p->figure.shadow);
        Sound_PlaySong(286);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, 343);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone) {
        TutorialOtenko_SetState(p, 3, 1);
        if (p->completionScript) {
            u32 handle = p->completionScript;
            p->completionScript = 0;
            Script_Call(handle, 0);
        }
    }
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_AppearAtMarker(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->targetX = TUTORIAL_OTENKO_REST_X;
        p->targetY = TUTORIAL_OTENKO_REST_Y;
        p->targetZ = 0;
        p->animation = 1;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 1, 0, p->entranceMirrored);
        p->flyVariant = 0;
        p->figure.sprite.flags &= ~1;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        TutorialOtenko_ProjectAndClampToScreen(p);
        p->figure.sprite.position.y += 8;
        p->bodyPosition.y = p->figure.sprite.position.y;
        ActorShadow_Disable(p->figure.shadow);
        Sound_PlaySong(286);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, 343);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone)
        TutorialOtenko_EnterPhase(p, 8);
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_AppearAtMarkerQuietly(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->targetX = TUTORIAL_OTENKO_REST_X;
        p->targetY = TUTORIAL_OTENKO_REST_Y;
        p->targetZ = 0;
        p->animation = 1;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 1, 0, p->entranceMirrored);
        p->flyVariant = 0;
        p->figure.sprite.flags &= ~1;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        TutorialOtenko_ProjectAndClampToScreen(p);
        p->figure.sprite.position.y += 8;
        p->bodyPosition.y = p->figure.sprite.position.y;
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, 343);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone)
        TutorialOtenko_EnterPhase(p, 8);
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_ShowInField(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->figure.sprite.flags &= ~1;
        p->figure.sprite.flags &= ~16;
        p->figure.sprite.flags &= ~32;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        p->figure.sprite.position.y += 160;
        p->bodyPosition.y = p->figure.sprite.position.y;
        ActorShadow_Enable(p->figure.shadow);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, 343);
        TutorialOtenko_EnterPhase(p, 0);
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 0, 4, 0);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->completionScript) {
        u32 handle = p->completionScript;
        p->completionScript = 0;
        Script_Call(handle, 0);
    }
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_ShowAtRest(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->figure.sprite.flags &= ~1;
        p->figure.sprite.flags |= DISPLAY_SPRITE_SCREEN_SPACE | DISPLAY_SPRITE_ALT_TILE_POOL;
        p->figure.sprite.paletteVariant = 127;
        p->figure.sprite.palette = 127;
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, 343);
        TutorialOtenko_EnterPhase(p, 0);
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 0, 4, 0);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->completionScript) {
        u32 handle = p->completionScript;
        p->completionScript = 0;
        Script_Call(handle, 0);
    }
}

static inline void TutorialOtenko_EnterHiddenState(struct TutorialOtenko *p)
{
    s32 i;

    p->figure.sprite.flags |= DISPLAY_SPRITE_HIDDEN;
    TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_MARKERS, 2);
    for (i = 0; i < 16; i++) {
        if (p->markers[i].state.control & TUTORIAL_OTENKO_MARKER_ACTIVE)
            TutorialOtenkoMarker_SetCallback(&p->markers[i], TutorialOtenkoMarker_WaitForPlayer);
    }
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Hide(struct TutorialOtenko *p)
{
    if (take(p)) {
        ScriptUtility_ClearControlFlag();
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_EnterHiddenState(p);
    }
}

// Provisional name: TutorialOtenko_FlyToRest

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

extern s16 gSineTable[];

static inline void set_direction(s16 angle, u8 *directionOut, u8 *flipOut)
{
    while (angle < 0)
        angle += 256;
    while (angle > 255)
        angle -= 256;
    angle = ((angle - 16) >> 5) & 7;
    {
        s32 choice = angle;
        if (choice == 4)
            *directionOut = 0;
        else if (choice == 0)
            *directionOut = 4;
        else if (choice < 4) {
            *directionOut = 4 - angle;
            *flipOut = 1;
        } else {
            *directionOut = angle - 4;
            *flipOut = 0;
        }
    }
}

void TutorialOtenko_FlyToRest(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->timer = 0;
        p->startX = p->figure.sprite.position.x;
        p->startY = p->figure.sprite.position.y;
        p->startZ = p->figure.sprite.position.z;
        p->animation = 0;
        p->bend = (p->frameCount & 1) ? 1 : -1;
        ActorShadow_Disable(p->figure.shadow);
        if (p->isDaytime && (s8)p->figure.sprite.palette != 127 && (p->figure.sprite.flags & 16))
            p->scaleFn = TutorialOtenko_GrowToFullSize;
        if (!p->flyVariant) {
            p->targetX = TUTORIAL_OTENKO_REST_X;
            p->targetY = TUTORIAL_OTENKO_REST_Y;
            p->targetZ = 0;
        } else if (gSunClock.phase != SUN_PHASE_NIGHT && gSunClock.phase != SUN_PHASE_PRE_SUNRISE &&
                   gSunClock.phase != SUN_PHASE_POST_SUNSET) {
            p->targetX = TUTORIAL_OTENKO_REST_X;
            p->targetY = 92;
            p->targetZ = 0;
        } else {
            p->targetX = TUTORIAL_OTENKO_REST_X;
            p->targetY = 75;
            p->targetZ = 0;
        }
    }
    p->heading = Math_Atan2(p->targetX - p->figure.sprite.position.x, p->targetY - p->figure.sprite.position.y);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->timer++ > 31) {
        p->figure.sprite.position.x = p->targetX;
        p->figure.sprite.position.y = p->targetY;
        TutorialOtenko_SetState(p, 3, 1);
        if (p->completionScript) {
            u32 handle = p->completionScript;
            p->completionScript = 0;
            Script_Call(handle, 0);
        }
    } else {
        set_direction(p->heading - 16, &p->directionRow, &p->flip);
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, p->animation, p->directionRow, p->flip);
        {
            s32 delta = p->targetX - p->startX;
            p->figure.sprite.position.x = p->startX + Div(delta * p->timer, 32);
        }
        {
            s32 delta = p->targetY - p->startY;
            s32 y = (u16)p->startY + Div(delta * p->timer, 32);
            s32 bend = p->bend;
            p->figure.sprite.position.y = y + bend * (gSineTable[(p->timer * 4) & 255] >> 7);
        }
    }
}

// Provisional name: TutorialOtenko_FlyToPoint

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_FlyToPoint(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->timer = 0;
        p->startX = p->figure.sprite.position.x;
        p->startY = p->figure.sprite.position.y;
        p->startZ = p->figure.sprite.position.z;
        p->deltaX = p->targetX - p->figure.sprite.position.x;
        p->deltaY = p->targetY - p->figure.sprite.position.y;
        p->animation = 0;
        p->bend = (p->frameCount & 1) ? 1 : -1;
        ActorShadow_Disable(p->figure.shadow);
        if ((s8)p->figure.sprite.palette != 127 && (p->figure.sprite.flags & 16))
            p->scaleFn = TutorialOtenko_GrowToFullSize;
    }
    p->heading = Math_Atan2(p->targetX - p->figure.sprite.position.x, p->targetY - p->figure.sprite.position.y);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->timer++ > 31) {
        p->figure.sprite.position.x = p->targetX;
        p->figure.sprite.position.y = p->targetY;
        TutorialOtenko_SetState(p, 3, 1);
        if (p->completionScript) {
            u32 handle = p->completionScript;
            p->completionScript = 0;
            Script_Call(handle, 0);
        }
    } else {
        set_direction(p->heading - 16, &p->directionRow, &p->flip);
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, p->animation, p->directionRow, p->flip);
        p->figure.sprite.position.x = p->startX + Div(p->deltaX * p->timer, 32);
        {
            s32 y = Div(p->deltaY * p->timer, 32);
            s32 sine = gSineTable[(p->timer * 4) & 255];
            s32 bend = p->bend;
            s32 product = bend * 30;
            product *= sine;
            sine = product >= 0 ? product >> 12 : -((-product) >> 12);
            p->figure.sprite.position.y = (u16)p->startY + y + sine;
        }
    }
}

extern s16 gSineTable[];

static inline s16 SetApproachDirection(s16 angle, u8 *directionOut, u8 *flipOut)
{
    while (angle < 0)
        angle += 256;
    while (angle > 255)
        angle -= 256;
    angle = ((angle - 16) >> 5) & 7;
    {
        s32 choice = angle;
        if (choice == 4)
            *directionOut = 0;
        else if (choice == 0)
            *directionOut = 4;
        else if (choice < 4) {
            *directionOut = 4 - angle;
            *flipOut = 1;
        } else {
            *directionOut = angle - 4;
            *flipOut = 0;
        }
    }
    return angle;
}

static inline void FinishApproach(struct TutorialOtenko *p)
{
    p->phase = 0;
    if (p->oldMode == 3 && p->mode == 3) {
        p->savedFrame = p->figure.anim.index;
        p->savedTimer = p->figure.anim.elapsed;
    }
    {
        u8 set = 1;
        p->entryPending = set | p->entryPending;
    }
    if (p->completionScript) {
        u32 handle = p->completionScript;
        p->completionScript = 0;
        Script_Call(handle, 0);
    }
}

/* Advance the sprite toward its scripted position and settle into its final facing. */
void TutorialOtenko_WalkToTarget(struct TutorialOtenko *p)
{
    s32 dx, dz, adx, adz;

    dx = p->targetX - p->figure.sprite.position.x;
    dz = p->targetZ - p->figure.sprite.position.z;
    p->heading = Math_Atan2(dx, dz);

    if (TakeApproachEntry(p)) {
        p->animation = 0;
        {
            s32 facing = SetApproachDirection(p->heading, &p->directionRow, &p->flip);
            facing -= 4;
            facing &= 7;
            p->facing = facing;
        }
        p->heightSettled = 0;
        ActorShadow_Enable(p->figure.shadow);
    }

    TutorialOtenko_Bob(p, &p->figure);
    Anim_SetSequence(&p->figure.anim, p->figure.animationTable, p->animation, p->directionRow, p->flip);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);

    adx = dx < 0 ? -dx : dx;
    adz = dz < 0 ? -dz : dz;
    if (adx + adz <= 9 && p->heightSettled != 0) {
        p->figure.sprite.position.x = p->targetX;
        p->figure.sprite.position.z = p->targetZ;
        if (p->targetFacing >= 0) {
            s8 row;
            u32 flip = 0;
            p->facing = p->targetFacing;
            row = p->targetFacing;
            row &= 7;
            if (row > 4) {
                row = (u8)(8 - row);
                flip = 1;
            }
            Anim_SetSequence(&p->figure.anim, p->figure.animationTable, p->animation, (u8)row, flip);
            p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
        }
        FinishApproach(p);
        return;
    }

    if (p->heightSettled == 0) {
        if (p->targetY > p->figure.sprite.position.y) {
            p->figure.sprite.position.y += 7;
            p->bodyPosition.y += 7;
            if (p->targetY < p->figure.sprite.position.y) {
                p->figure.sprite.position.y = p->targetY;
                p->bodyPosition.y = p->targetY;
                p->heightSettled = 1;
            }
        } else if (p->targetY < p->figure.sprite.position.y) {
            p->figure.sprite.position.y -= 7;
            p->bodyPosition.y -= 7;
            if (p->targetY > p->figure.sprite.position.y) {
                p->figure.sprite.position.y = p->targetY;
                p->bodyPosition.y = p->targetY;
                p->heightSettled = 1;
            }
        }
    }

    if (dx == 0 && dz == 0)
        return;
    {
        const s16 *sine = gSineTable;
        s16 sinv;
        p->deltaX = Div(sine[((s16)p->heading + 64) & 255], 500);
        sinv = sine[p->heading & 255];
        p->deltaZ = Div(sinv, 500);
        p->figure.sprite.position.x += p->deltaX;
        p->figure.sprite.position.z += p->deltaZ;
        p->bodyPosition.x = p->figure.sprite.position.x;
        p->bodyPosition.z = p->figure.sprite.position.z;
    }
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_PaletteFade(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 11;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 11, 0, 0);
        ActorShadow_Enable(p->figure.shadow);
        p->paletteFn = TutorialOtenkoPalette_BeginFade;
    }
    if (p->paletteFn)
        p->paletteFn(p);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone)
        p->figure.anim.index = 1;
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_PaletteFadeBack(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 19;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 19, 0, 0);
        ActorShadow_Enable(p->figure.shadow);
        p->paletteFn = TutorialOtenkoPalette_BeginReverseFade;
    }
    if (p->paletteFn)
        p->paletteFn(p);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Signal(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 18;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 18, 0, 0);
        ActorShadow_Enable(p->figure.shadow);
    }
    if (p->paletteFn)
        p->paletteFn(p);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone) {
        if (p->fadeScript) {
            u32 handle = p->fadeScript;
            p->fadeScript = 0;
            Script_Call(handle, 0);
        }
        if (p->animationDone)
            p->figure.anim.index = 1;
    }
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Glow(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 12;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 12, 0, 0);
        AnimData_SelectPaletteBank(p->figure.graphics.header, 346);
        DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
        p->figure.sprite.priority = 3;
        p->figure.sprite.flags &= ~1;
    }
}

/* Tentative role: Blink, emit a radial particle burst, and reset active child effects. */

s32 Mod(s32, s32);

void ImpactBurst_EmitBurst(void *, s32, s32, s32, s32, s32, s32, s32);

void ImpactParticleGroup_SpawnRadial(s32, s32, void *, s32, s32, s32, s32, s32, s32, s32, s32);

void TutorialOtenko_BlinkAndBurst(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 13;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 13, 0, 0);
        AnimData_SelectPaletteBank(p->figure.graphics.header, 346);
        DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
        p->blinkTimer = 0;
        p->blinkInterval = 15;
    }
    if (Mod(++p->blinkTimer, p->blinkInterval) == 0) {
        p->blinkTimer = 0;
        if (p->figure.sprite.flags & 1)
            p->figure.sprite.flags &= ~1;
        else
            p->figure.sprite.flags |= 1;
        if (--(*(u16 *)&p->blinkInterval) == 0) {
            s32 duration = 10;
            ImpactBurst_EmitBurst(&p->figure.sprite.position.x, 1, 512, 48, 8, 8, 8, 4);
            ImpactBurst_EmitBurst(&p->figure.sprite.position.x, 1, 512, 48, 8, 8, 8, 4);
            ImpactBurst_EmitBurst(&p->figure.sprite.position.x, 1, 512, 48, 8, 8, 8, 4);
            ImpactBurst_EmitBurst(&p->figure.sprite.position.x, 1, 512, 48, 8, 8, 8, 4);
            ImpactParticleGroup_SpawnRadial(1, 3, &p->figure.sprite.position.x, 32, 60, duration, 3, duration,
                                            5, 60, duration);
            ImpactParticleGroup_SpawnRadial(1, 3, &p->figure.sprite.position.x, 64, 60, duration, 3, duration,
                                            5, 60, duration);
            ImpactParticleGroup_SpawnRadial(1, 3, &p->figure.sprite.position.x, 96, 60, duration, 3, duration,
                                            5, 60, duration);
            ImpactParticleGroup_SpawnRadial(1, 3, &p->figure.sprite.position.x, 128, 60, duration, 3,
                                            duration, 5, 60, duration);
            ImpactParticleGroup_SpawnRadial(1, 3, &p->figure.sprite.position.x, 160, 60, duration, 3,
                                            duration, 5, 60, duration);
            ImpactParticleGroup_SpawnRadial(1, 3, &p->figure.sprite.position.x, 192, 60, duration, 3,
                                            duration, 5, 60, duration);
            ImpactParticleGroup_SpawnRadial(1, 3, &p->figure.sprite.position.x, 224, 60, duration, 3,
                                            duration, 5, 60, duration);
            ImpactParticleGroup_SpawnRadial(1, 3, &p->figure.sprite.position.x, 256, 60, duration, 3,
                                            duration, 5, 60, duration);
            ActorShadow_Disable(p->figure.shadow);
            TutorialOtenko_EnterHiddenState(p);
        }
    }
}

/* TutorialOtenko_ExpressionNone: Empty function in the animation state block; tentative no-op animation callback */

void TutorialOtenko_ExpressionNone(void)
{
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Smile(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 2;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 2, 0, p->mirrored);
        TutorialOtenko_RestorePlayback(p);
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_StartIdleWaitAtRest(p);
    }
    if (p->idleFn)
        p->idleFn(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Talk(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 3;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 3, 0, p->mirrored);
        TutorialOtenko_RestorePlayback(p);
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_StartIdleWaitAtRest(p);
    }
    if (p->idleFn)
        p->idleFn(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Grin(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 4;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 4, 0, p->mirrored);
        TutorialOtenko_RestorePlayback(p);
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_StartIdleWaitAtRest(p);
    }
    if (p->idleFn)
        p->idleFn(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Stern(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 5;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 5, 0, p->mirrored);
        TutorialOtenko_RestorePlayback(p);
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_StartIdleWaitAtRest(p);
    }
    if (p->idleFn)
        p->idleFn(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

static inline void rotate_v2(struct TutorialOtenko *p)
{
    switch (p->figure.anim.index & 7) {
        case 0:
        case 1:
        case 6:
        case 7:
            p->figure.bobStep = 1;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            p->figure.bobStep = -1;
            break;
    }
    if (Mod(p->figure.anim.elapsed, 5) == 0)
        p->figure.sprite.position.y += p->figure.bobStep;
}

void TutorialOtenko_Doze(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 6;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 6, 0, p->mirrored);
        TutorialOtenko_RestorePlayback(p);
        ActorShadow_Disable(p->figure.shadow);
    }
    if (p->idleFn)
        p->idleFn(p);
    rotate_v2(p);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Worry(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 7;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 7, 0, p->mirrored);
        TutorialOtenko_RestorePlayback(p);
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_StartIdleWaitAtRest(p);
    }
    if (p->idleFn)
        p->idleFn(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Dismay(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 8;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 8, 0, p->mirrored);
        TutorialOtenko_RestorePlayback(p);
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_StartIdleWaitAtRest(p);
    }
    if (p->idleFn)
        p->idleFn(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Surprise(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 9;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 9, 0, p->mirrored);
        TutorialOtenko_RestorePlayback(p);
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_StartIdleWaitAtRest(p);
    }
    if (p->idleFn)
        p->idleFn(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Vanish(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 10;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 10, 0, p->mirrored);
        ActorShadow_Disable(p->figure.shadow);
        Sound_PlaySong(287);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone) {
        if (p->releaseControl)
            ScriptUtility_ClearControlFlag();
        TutorialOtenko_EnterHiddenState(p);
    }
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Grow(struct TutorialOtenko *p)
{
    /* the sprite's scale bytes, which this struct names palette fields */
    s32 scaleX, scaleY;
    if (take(p))
        ActorShadow_Disable(p->figure.shadow);
    TutorialOtenko_Bob(p, &p->figure);
    scaleX = (s8)p->figure.sprite.palette;
    scaleY = (s8)p->figure.sprite.paletteVariant;
    scaleX++;
    scaleY++;
    if (scaleX > 127) {
        scaleY = 127;
        scaleX = 127;
    }
    p->figure.sprite.palette = scaleX;
    p->figure.sprite.paletteVariant = scaleY;
}

/* Tentative role: initialize and advance a rotating animated effect.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_Shrink(struct TutorialOtenko *p)
{
    /* the sprite's scale bytes, which this struct names palette fields */
    s32 scaleX, scaleY;
    if (take(p))
        ActorShadow_Disable(p->figure.shadow);
    TutorialOtenko_Bob(p, &p->figure);
    scaleX = (s8)p->figure.sprite.palette;
    scaleY = (s8)p->figure.sprite.paletteVariant;
    scaleX--;
    scaleY--;
    if (scaleX < 64) {
        scaleY = 64;
        scaleX = 64;
    }
    p->figure.sprite.palette = scaleX;
    p->figure.sprite.paletteVariant = scaleY;
}

/* Tentative role: initialize and advance an animation with a previous-state callback.
 * Cleanup: local flag, flip-mask, frame-factor and timer register hints. */

void TutorialOtenko_FadeExpression(struct TutorialOtenko *p)
{
    if (take(p)) {
        p->animation = 11;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 11, 0, p->mirrored);
        ActorShadow_Disable(p->figure.shadow);
        p->paletteFn = TutorialOtenkoPalette_BeginFade;
    }
    if (p->paletteFn)
        p->paletteFn(p);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone)
        p->figure.anim.index = 1;
}

/* TutorialOtenko_UpdateInactive: Empty handler provisionally interpreted as an inactive animation callback */

void TutorialOtenko_UpdateInactive(void)
{
}

static inline u8 TutorialOtenkoMarker_IsRegion(u32 current, u32 region)
{
    if (current == region)
        return TRUE;
    return FALSE;
}

/* TUTORIAL_OTENKO_MODE_MARKERS (Otenko hidden): show each marker only while the player is in one
 * of its regions, then run the callback of every configured, shown marker. */
void TutorialOtenko_UpdateMarkers(struct TutorialOtenko *p)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        struct TutorialOtenkoMarker *markers = p->markers;
        s32 visible = 0;
        if (visible < p->markers[i].state.regionCount) {
            u32 current = gGameState->region;
            s32 j;
            for (j = 0; j < p->markers[i].state.regionCount; j++) {
                if (TutorialOtenkoMarker_IsRegion(current, p->markers[i].state.regions[j]))
                    visible = 1;
            }
        }
        if (visible)
            markers[i].sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
        else
            markers[i].sprite.flags |= DISPLAY_SPRITE_HIDDEN;
    }
    for (i = 0; i < 16; i++) {
        if (p->markers[i].state.control & TUTORIAL_OTENKO_MARKER_ACTIVE) {
            if (!(p->markers[i].sprite.flags & DISPLAY_SPRITE_HIDDEN)) {
                if (p->markers[i].state.countdown)
                    p->markers[i].state.countdown--;
                p->markers[i].state.callback(p, &p->markers[i]);
            }
        }
    }
}

/* TUTORIAL_OTENKO_MODE_MOTION: keep the scene body on Otenko, then run the move. */

static void (*sTutorialOtenkoMotionHandlers[])() = {
    TutorialOtenko_Hover,
    TutorialOtenko_AppearInField,
    TutorialOtenko_AppearOnScreen,
    TutorialOtenko_AppearAtMarker,
    TutorialOtenko_AppearAtMarkerQuietly,
    TutorialOtenko_ShowInField,
    TutorialOtenko_ShowAtRest,
    TutorialOtenko_Hide,
    TutorialOtenko_FlyToRest,
    TutorialOtenko_FlyToPoint,
    TutorialOtenko_WalkToTarget,
    TutorialOtenko_PaletteFade,
    TutorialOtenko_PaletteFadeBack,
    TutorialOtenko_Signal,
    TutorialOtenko_Glow,
    TutorialOtenko_BlinkAndBurst,
};

void TutorialOtenko_UpdateMotion(struct TutorialOtenko *p)
{
    p->body.position.x = p->bodyPosition.x;
    p->body.position.y = p->bodyPosition.y;
    p->body.position.z = p->bodyPosition.z;
    sTutorialOtenkoMotionHandlers[p->phase](p);
}

static void *sTutorialOtenkoExpressionHandlers[] = {
    TutorialOtenko_ExpressionNone,
    TutorialOtenko_Smile,
    TutorialOtenko_Talk,
    TutorialOtenko_Grin,
    TutorialOtenko_Stern,
    TutorialOtenko_Doze,
    TutorialOtenko_Worry,
    TutorialOtenko_Dismay,
    TutorialOtenko_Surprise,
    TutorialOtenko_Vanish,
    TutorialOtenko_Grow,
    TutorialOtenko_Shrink,
    NULL,
    TutorialOtenko_FadeExpression,
    NULL,
};

s32 Callback_InvokeActor(void *, void *);

void TutorialOtenko_UpdateExpression(struct TutorialOtenko *p)
{
    Callback_InvokeActor(p, sTutorialOtenkoExpressionHandlers[p->phase]);
}

/* Each frame: highlight the nearest marker, then run the handler of the current mode. */

static void (*sTutorialOtenkoModeHandlers[])() = {
    TutorialOtenko_UpdateInactive,
    TutorialOtenko_UpdateMarkers,
    TutorialOtenko_UpdateMotion,
    TutorialOtenko_UpdateExpression,
};

void TutorialOtenko_UpdateMode(struct TutorialOtenko *p)
{
    TutorialOtenko_HighlightNearestMarker(p);
    sTutorialOtenkoModeHandlers[p->mode](p);
}

/* A script message to Otenko's name whose first value is 0 removes him. */

#include "engine/message_queue.h"

void Task_Kill(void *);

void TutorialOtenko_HandleMessages(struct TutorialOtenko *p)
{
    struct QueueMessage *message;
    s32 n = MessageQueue_GetMessagesById(p->messageId, &message);
    message += n - 1;
    while (--n >= 0) {
        if (*(u16 *)message->values == 0)
            Task_Kill(p);
        message--;
    }
}

/* The task callback: handle messages, run the mode, the grow and jingle steps, count the frame. */

s32 TutorialOtenko_Update(struct TutorialOtenko *p)
{
    TutorialOtenko_HandleMessages(p);
    if (!p->mode)
        return 1;
    TutorialOtenko_UpdateMode(p);
    if (p->scaleFn)
        p->scaleFn(p);
    if (p->soundFn)
        p->soundFn(p);
    p->frameCount++;
}

/* The task destructor: release the sprites and the scene body, clear gTutorialOtenko. */

void Sprite_Remove(void *);

void Shadow_Destroy(void *);

s32 SceneBody_GetById(u16);

void SceneBody_Unregister(void *);

s32 TutorialOtenko_Destroy(struct TutorialOtenko *p)
{
    s32 i;
    Sprite_Remove(&p->figure.sprite);
    Shadow_Destroy(p->figure.shadow);
    for (i = 0; i < 16; i++)
        Sprite_Remove(&p->markers[i]);
    if (SceneBody_GetById(p->messageId))
        SceneBody_Unregister(&p->body);
    gTutorialOtenko = 0;
}

void Terrain_GetBoxMinPosition(u16, void *);
u8 *Script_GetPc(void);
s32 Region_FindContaining(void *);

/* Script command A3AA (unused by the shipped scripts): place the first free hint marker.
 * Keywords: 't' type (0 plain, 1 glowing, 2 switch), 'r' orientation, 'A' control flag,
 * 'R' a terrain box or 'p' x,y,z for the spot, 'm' regions it shows in, 'C' completion script,
 * 'a' start script, 'u' fly variant. The marker sprite stands 60 units in front of the spot. */
void TutorialOtenko_PlaceMarkerFromScript(void)
{
    struct Vec position;
    struct TutorialOtenko *otenko = gTutorialOtenko;
    s32 i, j;

    if (!otenko) {
        otenko = TutorialOtenko_GetOrCreate(0xBB34, 0);
        if (!otenko)
            return;
    }

    for (i = 0; i < 16; i++) {
        struct TutorialOtenkoMarker *marker = &otenko->markers[i];
        struct TutorialOtenkoMarkerState *state = &marker->state;
        struct DisplaySequenceSprite *sprite;

        if (!(state->control & TUTORIAL_OTENKO_MARKER_FREE))
            continue;

        state->control = TUTORIAL_OTENKO_MARKER_ACTIVE;
        switch (Script_GetKeywordValue('t', 0)) {
            case 0:
                state->paletteBank = 104;
                TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MARKERS, 1);
                TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_WaitForPlayer);
                break;
            case 1:
                state->control |= TUTORIAL_OTENKO_MARKER_GLOWING;
                state->paletteBank = 104;
                TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MARKERS, 4);
                TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_Glow);
                break;
            case 2:
                state->control |= TUTORIAL_OTENKO_MARKER_SWITCH;
                state->paletteBank = 107;
                marker->sprite.frame = 1;
                TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MARKERS, 1);
                TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_WaitForPlayer);
                break;
        }

        sprite = &marker->sprite;
        marker->state.orientation = Script_GetKeywordValue('r', 0);
        marker->state.controlFlag = Script_GetKeywordValue('A', 0);
        if (Script_SeekToKeyword('R')) {
            Terrain_GetBoxMinPosition(Script_GetValue(), &position);
        } else if (Script_SeekToKeyword('p')) {
            position.x = Script_GetValue();
            position.y = Script_GetValue() - 64;
            position.z = Script_GetValue();
        } else {
            return;
        }

        if (marker->state.orientation) {
            sprite->position.x = marker->world.x = position.x;
            sprite->position.y = marker->world.y = position.y;
            marker->world.z = position.z;
            sprite->position.z = position.z - 128;
        } else {
            marker->world.x = position.x;
            sprite->position.x = position.x - 128;
            sprite->position.y = marker->world.y = position.y;
            sprite->position.z = marker->world.z = position.z;
        }
        sprite->position.x += 60;
        sprite->position.z += 60;
        sprite->position.y += 84;
        sprite->priority = 2;

        if (Script_SeekToKeyword('m')) {
            marker->state.regionCount = 0;
            while (Script_GetPc()) {
                marker->state.regions[marker->state.regionCount] = Script_GetValue();
                marker->state.regionCount++;
            }
        } else {
            marker->state.regionCount = 1;
            marker->state.regions[0] = Region_FindContaining(&position);
        }

        if (Script_SeekToKeyword('C'))
            otenko->markers[i].completionScript = Script_GetValue();
        else
            otenko->markers[i].completionScript = 0;
        if (Script_SeekToKeyword('a'))
            otenko->markers[i].startScript = Script_GetValue();
        else
            otenko->markers[i].startScript = 0;
        otenko->markers[i].state.flyVariant = Script_GetKeywordValue('u', 0);

        if (!state->orientation) {
            otenko->markerHeading = -64;
        } else {
            otenko->markers[i].sprite.flags |= DISPLAY_SPRITE_MIRRORED;
            otenko->markerHeading = 64;
        }

        /* The ROM walks the regions again with nothing left in the body. */
        for (j = 0; j < marker->state.regionCount; j++) {
            DEBUG_PRINT();
        }
        return;
    }
}

// Provisional name: TutorialOtenko_SetupFromScript

void TutorialOtenko_SetupFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    struct DisplaySequenceSprite *obj;
    if (!otenko)
        otenko = TutorialOtenko_GetOrCreate(0xbb34, 0);
    obj = &otenko->figure.sprite;
    AnimData_SelectPaletteBank(otenko->figure.graphics.header, 343);
    otenko->figure.sprite.priority = 0;
    otenko->mirrored = 0;
    otenko->messageId = Script_GetValue();
    otenko->entranceMirrored = Script_GetKeywordValue(0x72, 0);
    otenko->controlFlag = Script_GetKeywordValue(0x41, 0);
    if (Script_SeekToKeyword(0x70)) {
        obj->position.x = otenko->bodyPosition.x = Script_GetValue();
        obj->position.y = otenko->bodyPosition.y = Script_GetValue();
        obj->position.z = otenko->bodyPosition.z = Script_GetValue();
    } else {
        obj->position.x = otenko->bodyPosition.x = otenko->owner->position.x;
        obj->position.y = otenko->bodyPosition.y = otenko->owner->position.y;
        obj->position.z = otenko->bodyPosition.z = otenko->owner->position.z;
    }
    if (Script_SeekToKeyword(0x63))
        otenko->completionScript = (void *)Script_GetValue();
    otenko->entrance = Script_GetKeywordValue(0x73, 0);
    if (gSunClock.phase != SUN_PHASE_NIGHT && gSunClock.phase != SUN_PHASE_PRE_SUNRISE &&
        gSunClock.phase != SUN_PHASE_POST_SUNSET)
        otenko->isDaytime = 1;
    else
        otenko->isDaytime = 0;
    ActorShadow_Disable(otenko->figure.shadow);
    otenko->figure.sprite.flags |= 1;
    switch (otenko->entrance) {
        case 0:
            TutorialOtenko_SetState(otenko, 0, 0);
            break;
        case 1:
            TutorialOtenko_SetState(otenko, 2, 1);
            break;
        case 2:
            TutorialOtenko_SetState(otenko, 2, 2);
            break;
        case 3:
            TutorialOtenko_SetState(otenko, 2, 3);
            break;
        case 4:
            TutorialOtenko_SetState(otenko, 2, 5);
            break;
        case 5:
            TutorialOtenko_SetState(otenko, 2, 6);
            break;
    }
}

s32 AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
void Sprite_SetOriginStub(void *, s32, s32);
void Shadow_Initialize(void *, void *, s32);

static inline void ActorInit_InitMainSprite(struct TutorialOtenko *p,
                                            struct DisplaySequenceSprite *obj)
{
    p->figure.animationTable = (u32)ScriptProc_Start(0x922e, 0xc6a0);
    AnimData_Load(p->figure.graphics.header, 0x97d3);
    Sprite_Init(obj, p->figure.graphics.header, 0);
    Sprite_SetOriginStub(obj, -8, -19);
    obj->priority = 0;
    obj->flags = 3;
}

static inline void TutorialOtenkoMarker_Init(TutorialOtenkoMarkerFn callback,
                                            struct TutorialOtenkoMarker *child)
{
    child->state.control = 2;
    child->state.callback = callback;
    child->state.control |= 1;
}

/* Initialize the singleton controller, its palette banks and child sprites. */
s32 TutorialOtenko_Init(void *arg0)
{
    struct TutorialOtenko *p = arg0;
    struct DisplaySequenceSprite *obj;
    void *shadow;
    const u16 *palette, *src;
    u16 *dst;
    s32 i;
    u32 mask;
    gTutorialOtenko = arg0;
    p->owner = gPlayers[0];
    obj = &p->figure.sprite;
    ActorInit_InitMainSprite(p, obj);
    shadow = p->figure.shadow;
    Shadow_Initialize(shadow, &p->figure.sprite.position.x, 0);
    ActorShadow_Disable(shadow);
    p->figure.bobStep = 1;
    p->figure.bobTimer = 0;
    p->counter = 0;
    {
        struct TutorialOtenkoGraphics *graphics = &p->figure.graphics;
        p->savedPalette = graphics->palette;
    }
    palette = p->savedPalette;
    mask = 0xffff;
    src = palette;
    dst = p->fadeFrom;
    for (i = 15; i >= 0; i--) {
        dst[16] = *src;
        *dst = *src & mask;
        src++;
        dst++;
    }
    {
        const u16 *src2 = palette + 16;
        u16 *dst2 = p->fadeTo;
        for (i = 15; i >= 0; i--) {
            *dst2 = *src2;
            src2++;
            dst2++;
        }
    }
    p->directionRow = 0;
    p->heading = 0;
    p->flip = 0;
    for (i = 0; i < 16; i++) {
        struct TutorialOtenkoMarker *child = &p->markers[i];
        void *data = child->graphics.header;
        AnimData_Load(data, 0xa850);
        Sprite_Init(child, data, 0);
        Sprite_SetOriginStub(child, -8, -16);
        child->sprite.flags = DISPLAY_SPRITE_HIDDEN;
        child->state.index = i;
        TutorialOtenkoMarker_Init(TutorialOtenkoMarker_Idle, child);
    }
    p->scaleFn = 0;
    p->soundFn = 0;
    p->figure.sprite.position.x = 0;
    p->figure.sprite.position.y = 0;
    p->figure.sprite.position.z = 0;
    p->deltaZ = 0;
    p->deltaY = 0;
    p->deltaX = 0;
    p->restY = 0;
    p->targetX = TUTORIAL_OTENKO_REST_X;
    p->targetY = TUTORIAL_OTENKO_REST_Y;
    p->targetZ = 0;
    p->interactionRadius = 200;
    if (!SceneBody_GetById(p->messageId))
        SceneBody_Init(&p->body, p->messageId, &p->bodyPosition, 0, 7, p);
    p->frameCount = 0;
    return 0;
}

void TutorialOtenko_RemoveFromScript(void)
{
    Task_Kill(gTutorialOtenko);
}

/* Create the singleton animated controller and install its task callbacks. */

struct TutorialOtenko *Task_Create(u32, u32);

void Task_SetCallbacks(void *, void (*)(void *), void (*)(void *));

s32 TutorialOtenko_Init(void *);

struct TutorialOtenko *TutorialOtenko_GetOrCreate(u32 resource, u32 unused)
{
    struct TutorialOtenko *p;
    if (gTutorialOtenko)
        return gTutorialOtenko;
    p = Task_Create(11, 0xfa4);
    if (p) {
        p->messageId = resource;
        Task_SetCallbacks(p, TutorialOtenko_Update, TutorialOtenko_Destroy);
        if (TutorialOtenko_Init(p) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

s32 SunClock_GetPhase(void);

s32 TimeDisplay_GetLightPhaseGroup(void)
{
    s32 r;
    switch (SunClock_GetPhase()) {
        case 1:
        case 2:
        case 3:
            r = 0;
            break;
        case 0:
        case 4:
        case 5:
            r = 1;
            break;
        default:
            r = -1;
            break;
    }
    return r;
}

u32 SunClock_GetPackedDate(void);

void Clock_UnpackDate(u32 *, u32 *, u32 *, u32);

u32 TimeDisplay_GetCurrentMonth(void)
{
    u32 a;
    u32 b;
    u32 c;
    Clock_UnpackDate(&a, &b, &c, SunClock_GetPackedDate());
    return b;
}

/* Initialize the controller's background layers and palette. */

void Bg_ClearTilemap(u32);

void BgGfx_LoadTilemapSimple(u32, u32, u32, u32, u32);

void *ScriptProc_Start(u32, u32);

void Bg_SetupLayers(u32, u32, void *, u32, u32, u32, u32 *);

void Bg_SetPriority(u32, u32);

void TimeDisplay_InitBackgrounds(struct Display *p)
{
    void *resource;
    u32 layer;
    Bg_ClearTilemap(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    Bg_ClearTilemap(2);
    Bg_ClearTilemap(3);
    resource = ScriptProc_Start(0xc091, 0xc5a7);
    p->resource = resource;
    layer = 0;
    Bg_SetupLayers(1, 16, resource, 0, 0, 1, &layer);
    Bg_SetPriority(2, 2);
    layer = 1;
    Bg_SetupLayers(2, 0, resource, 0, 0, 1, &layer);
    Bg_SetPriority(3, 3);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    CpuSet((u8 *)ScriptProc_Start(0x92b3, 0x91d) + 20, gBgPaletteBuffer, 256);
}

void ResourceHeader_Relocate(u8 *, void *);

void AnimSprite_InitLinked(void *, void *, u32, u32, u32, u32, u32, u32);

void TimeDisplay_HideAnimatedObjects(struct Display *);

void TimeDisplay_InitAnimatedObjects(struct Display *p)
{
    void *data = ScriptProc_Start(0xCB05, 0x731D);
    ResourceHeader_Relocate(p->keyframes, data);
    AnimSprite_InitLinked(&p->widgets[0], p->keyframes, 1, 0x10, 0, 0, 0, 0);
    AnimSprite_InitLinked(&p->widgets[1], p->keyframes, 2, 0x10, 0, 0, 0, 0);
    AnimSprite_InitLinked(&p->widgets[2], p->keyframes, 11, 0x10, 2, 0, 0, 0);
    AnimSprite_InitLinked(&p->widgets[3], p->keyframes, 11, 0x10, 2, 0, 0, 0);
    AnimSprite_InitLinked(&p->widgets[8], p->keyframes, 0, 0x10, 0, 0, 0, 0);
    AnimSprite_InitLinked(&p->widgets[4], p->keyframes, 7, 0x10, 0, 0, 0, 0);
    AnimSprite_InitLinked(&p->widgets[5], p->keyframes, 3, 0x10, 0, 0, 0, 0);
    AnimSprite_InitLinked(&p->widgets[6], p->keyframes, 7, 0x30, 1, 0, 0, 0);
    AnimSprite_InitLinked(&p->widgets[7], p->keyframes, 3, 0x30, 1, 0, 0, 0);
    TimeDisplay_HideAnimatedObjects(p);
}

/* Hide all nine animated display objects. */

void TimeDisplay_HideAnimatedObjects(struct Display *p)
{
    p->widgets[0].flags |= 1;
    p->widgets[6].flags |= 1;
    p->widgets[7].flags |= 1;
    p->widgets[1].flags |= 1;
    p->widgets[3].flags |= 1;
    p->widgets[2].flags |= 1;
    p->widgets[4].flags |= 1;
    p->widgets[5].flags |= 1;
    p->widgets[8].flags |= 1;
}

/* Release the nine animated display objects. */

void Anim_Remove(void *);

void TimeDisplay_RemoveAnimatedObjects(struct Display *p)
{
    Anim_Remove(&p->widgets[7]);
    Anim_Remove(&p->widgets[6]);
    Anim_Remove(&p->widgets[8]);
    Anim_Remove(&p->widgets[3]);
    Anim_Remove(&p->widgets[2]);
    Anim_Remove(&p->widgets[5]);
    Anim_Remove(&p->widgets[4]);
    Anim_Remove(&p->widgets[1]);
    Anim_Remove(&p->widgets[0]);
}

void Anim_LoadKeyframe(void *, u8 *, u16, s32);

void TimeDisplay_SetSelectionKeyframe(struct Display *p)
{
    Anim_LoadKeyframe(&p->widgets[2], p->keyframes, (u16)(p->selection + 12), 0);
}

/* Show the paired foreground objects and their associated objects. */

void TimeDisplay_ShowPairedSprites(struct Display *p)
{
    struct TextEntryWidget *left = &p->widgets[4], *right;
    left->flags &= ~1;
    right = &p->widgets[5];
    right->flags &= ~1;
    p->widgets[6].flags &= ~1;
    p->widgets[7].flags &= ~1;
}

/* Advance a paired four-frame display every tenth update. */

static const u8 sTutorialOtenkoPairedFrames[] = {0x7, 0x3, 0x8, 0x4, 0x9, 0x5, 0xA, 0x6};

void memcpy(void *, const void *, u32);

void TimeDisplay_UpdatePairedSprites(struct Display *p)
{
    u8 frames[4][2];
    if (Mod(++p->pairTicks, 10) == 0) {
        memcpy(frames, sTutorialOtenkoPairedFrames, 8);
        if (++p->pairFrame > 3)
            p->pairFrame = 0;
        Anim_LoadKeyframe(&p->widgets[4], p->keyframes, frames[p->pairFrame][0], 0);
        Anim_LoadKeyframe(&p->widgets[5], p->keyframes, frames[p->pairFrame][1], 0);
    }
}
