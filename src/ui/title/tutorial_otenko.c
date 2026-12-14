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
void AnimData_SelectPaletteBank(void *, s32);

void TutorialOtenkoPalette_UpdateFade(struct TutorialOtenko *);

void TutorialOtenkoPalette_UpdateFadeAndNotify(struct TutorialOtenko *);

/* Start a 50-frame blend from palette 0 of Otenko's graphics to palette 1, shown through
 * fadeOutput. In a move (PaletteFade) the end runs fadeScript as well. */

void TutorialOtenkoPalette_BeginFade(struct TutorialOtenko *p)
{
    p->fadeStep = 0;
    p->fadeLength = 50;
    AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_FADED);
    p->savedPalette = p->figure.graphics.palette;
    p->figure.graphics.palette = p->fadeOutput;
    if (p->mode == TUTORIAL_OTENKO_MODE_MOTION)
        p->paletteFn = TutorialOtenkoPalette_UpdateFadeAndNotify;
    else
        p->paletteFn = TutorialOtenkoPalette_UpdateFade;
}

s32 Div(s32, s32);

/* Enter PHASE of the current mode; the handler sees entryPending on its next frame. Between two
 * expressions the animation frame is kept, so the face changes without restarting the bob. */
static inline void TutorialOtenko_EnterPhase(struct TutorialOtenko *otenko, u16 phase)
{
    otenko->phase = phase;
    if (otenko->oldMode == TUTORIAL_OTENKO_MODE_EXPRESSION && otenko->mode == TUTORIAL_OTENKO_MODE_EXPRESSION) {
        otenko->savedFrame = otenko->figure.anim.index;
        otenko->savedTimer = otenko->figure.anim.elapsed;
    }
    {
        u8 one = 1;
        otenko->entryPending |= one;
    }
}

/* Enter MODE at PHASE (enum TutorialOtenkoMode and its phase enum). */
static inline void TutorialOtenko_SetState(struct TutorialOtenko *otenko, u32 mode, u16 phase)
{
    otenko->oldMode = otenko->mode;
    otenko->mode = mode;
    TutorialOtenko_EnterPhase(otenko, phase);
}

/* One frame of the blend; at the end keep the faded palette bank. */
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
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_FADED);
        p->figure.graphics.palette = p->savedPalette;
    }
}

void Script_Call(u32, s32);

/* The same, and run fadeScript at the end. */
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
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_FADED);
        p->figure.graphics.palette = p->savedPalette;
        if (p->fadeScript) {
            u32 handle = p->fadeScript;
            p->fadeScript = 0;
            Script_Call(handle, 0);
        }
    }
}

void TutorialOtenkoPalette_UpdateReverseFade(struct TutorialOtenko *);

/* Start the blend backward (step 50 down to 0) from the faded palette bank. */

void TutorialOtenkoPalette_BeginReverseFade(struct TutorialOtenko *p)
{
    const u16 *src;
    s32 i;
    p->fadeStep = 50;
    p->fadeLength = 50;
    AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
    p->savedPalette = p->figure.graphics.palette;
    AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_FADED);
    src = p->figure.graphics.palette;
    for (i = 0; i < 16; i++)
        p->fadeOutput[i] = src[i];
    p->figure.graphics.palette = p->fadeOutput;
    p->paletteFn = TutorialOtenkoPalette_UpdateReverseFade;
}

/* One frame of it; at the end restore the normal bank and signal (TUTORIAL_OTENKO_MOTION_SIGNAL). */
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
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
        p->figure.graphics.palette = p->savedPalette;
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_SIGNAL);
    }
}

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

/* Turn Otenko's field position into a screen position (the isometric projection) clamped to
 * the screen, and draw him in screen space from now on. */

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
    dx = p->owner->body.position.x - marker->world.x - xOffset;
    dz = p->owner->body.position.z - marker->world.z - zOffset;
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
    height = marker->world.y - p->owner->body.position.y;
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
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_MARKERS, TUTORIAL_OTENKO_MARKERS_SWITCHED);
        TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_Release);
        TutorialOtenko_SetControlFlag(p);
    } else {
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_MARKERS, TUTORIAL_OTENKO_MARKERS_AWAY);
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
        dx = p->owner->body.position.x - marker->world.x - xOffset;
        dz = p->owner->body.position.z - marker->world.z - zOffset;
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
        height = marker->world.y - p->owner->body.position.y;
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

/* scaleFn: grow two steps a frame to full size (127), then stop. The sprite's scale bytes are the
 * fields DisplaySequenceSprite names palette and paletteVariant. */
void TutorialOtenko_GrowToFullSize(struct TutorialOtenko *p)
{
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

/* On entering a face: if Otenko is at the rest corner, start the idle wait (and grow to full size
 * by day); elsewhere no idle step runs. */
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
        if (p->isDaytime && (s8)p->figure.sprite.palette != 127 && (p->figure.sprite.flags & DISPLAY_SPRITE_SCREEN_SPACE))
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

/* idleFn at rest: any button restarts the wait; after idleDelay frames without one (30 seconds
 * at night, 3 minutes by day) Otenko dozes, remembering his face. */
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
            TutorialOtenko_EnterPhase(p, TUTORIAL_OTENKO_EXPRESSION_DOZE);
            p->idleFn = TutorialOtenko_DozeUntilInput;
            p->figure.bobTimer = 0;
            p->restY = p->figure.sprite.position.y;
        }
    }
}

void Anim_SetSequence(void *, u32, u32, u32, u32);

void ActorShadow_Disable(void *);

void Sound_PlaySong(s32);

void ActorShadow_Enable(void *);

/* idleFn while dozing: on a button, finish the current loop of the doze, then return to the face. */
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
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_EXPRESSION, p->savedPhase);
    }
}

void Sound_PlaySong(s32);

void TutorialOtenko_StartJingleDelay(struct TutorialOtenko *);

/* A marker was activated: play the appear song and, through soundFn, the chime 12 frames later. */
void TutorialOtenko_StartJingle(struct TutorialOtenko *p)
{
    Sound_PlaySong(SE_TUTORIAL_OTENKO_APPEAR);
    p->soundFn = TutorialOtenko_StartJingleDelay;
}

void TutorialOtenko_UpdateJingleDelay(struct TutorialOtenko *);

void TutorialOtenko_StartJingleDelay(struct TutorialOtenko *p)
{
    p->jingleDelay = 12;
    p->soundFn = TutorialOtenko_UpdateJingleDelay;
}

/* soundFn: after 12 frames play the chime by day; at night it only reads the clock. */
void TutorialOtenko_UpdateJingleDelay(struct TutorialOtenko *p)
{
    if (--p->jingleDelay == 0) {
        p->soundFn = 0;
        if ((u8)(gSunClock.phase - SUN_PHASE_POST_SUNRISE) <=
            SUN_PHASE_PRE_SUNSET - SUN_PHASE_POST_SUNRISE)
            Sound_PlaySong(SE_TUTORIAL_OTENKO_CHIME);
        else
            SunClock_GetBaseHour();
    }
}

struct TutorialOtenko *TutorialOtenko_GetOrCreate(u32, u32);

/* Script command A99F. */
void TutorialOtenko_SmileFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_SMILE);
}

/* Script command 0447. */
void TutorialOtenko_TalkFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_TALK);
}

/* Script command 03CA. */
void TutorialOtenko_GrinFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_GRIN);
}

/* Script command 225B. */
void TutorialOtenko_SternFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_STERN);
}

/* Script command FA5D. */
void TutorialOtenko_DozeFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_DOZE);
}

/* Script command B838. */
void TutorialOtenko_WorryFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_WORRY);
}

/* Script command 667C. */
void TutorialOtenko_DismayFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_DISMAY);
}

/* Script command 3E17. */
void TutorialOtenko_SurpriseFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_SURPRISE);
}

/* Script command: configure the singleton animation controller. */

s32 Script_SeekToKeyword(s32);

s32 Script_GetValue(void);

s32 Script_GetKeywordValue(s32, s32);

/* Script command AB9C: turn into light and hide ('p': clear script control after it); ignored
 * while Otenko is hidden. */
void TutorialOtenko_VanishFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0)
        return;
    otenko->releaseControl = Script_GetKeywordValue('p', 0);
    if (otenko->figure.sprite.flags & DISPLAY_SPRITE_HIDDEN)
        return;
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_VANISH);
}

void ScriptUtility_ClearControlFlag(void);

/* Set a face by number (the phase of TUTORIAL_OTENKO_MODE_EXPRESSION) and remember it for
 * waking; 12 plays the chime and 14 clears script control instead. Not reached from the
 * registry: no key or caller of it, GrowFromScript, ShrinkFromScript or FadeFromScript was found. */
void TutorialOtenko_SetExpression(u32 phase)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    if (phase == TUTORIAL_OTENKO_EXPRESSION_JINGLE) {
        Sound_PlaySong(SE_TUTORIAL_OTENKO_CHIME);
        return;
    }
    if (phase == TUTORIAL_OTENKO_EXPRESSION_RELEASE) {
        ScriptUtility_ClearControlFlag();
        return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, (u16)phase);
    otenko->savedPhase = otenko->phase;
}

void TutorialOtenko_GrowFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_GROW);
}

void TutorialOtenko_ShrinkFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_SHRINK);
}

void TutorialOtenko_FadeFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_FADE);
}

/* Script command: configure the singleton animation controller. */

/* Walk on the ground to 't' x,y,z (y raised by 160), default the player; 'd' final facing,
 * 'p' completion script. */
void TutorialOtenko_WalkToFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    if (Script_SeekToKeyword('t')) {
        otenko->targetX = Script_GetValue();
        otenko->targetY = Script_GetValue() + 160;
        otenko->targetZ = Script_GetValue();
    } else {
        otenko->targetX = otenko->owner->body.position.x;
        otenko->targetY = otenko->owner->body.position.y + 160;
        otenko->targetZ = otenko->owner->body.position.z;
    }
    otenko->targetFacing = Script_GetKeywordValue('d', -1);
    otenko->completionScript = Script_GetKeywordValue('p', 0);
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_WALK_TO_TARGET);
}

/* Script command: configure the singleton animation controller. */

/* Fly in an arc to the rest corner ('u' picks the height, 'p' completion script). */
void TutorialOtenko_FlyToRestFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    otenko->flyVariant = Script_GetKeywordValue('u', 0);
    otenko->completionScript = Script_GetKeywordValue('p', 0);
    TutorialOtenko_ProjectAndClampToScreen(otenko);
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_FLY_TO_REST);
}

/* Script command: configure the singleton animation controller. */

/* Fly in a 32-frame arc to screen point 't' x,y ('p' completion script). The title demo uses
 * it to send Otenko from (60,142) to (180,140) for the second page (measured). */
void TutorialOtenko_FlyToFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    otenko->completionScript = Script_GetKeywordValue('p', 0);
    if (Script_SeekToKeyword('t')) {
        otenko->targetX = Script_GetValue();
        otenko->targetY = Script_GetValue();
    } else {
        otenko->targetY = 0;
        otenko->targetX = 0;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_FLY_TO_POINT);
}

/* Script command: configure the singleton animation controller. */

/* Hover facing 'd' (0-7; 5-7 are 3-1 mirrored). */
void TutorialOtenko_HoverFacingFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    {
        u8 direction = Script_GetKeywordValue('d', 0);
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
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_HOVER);
}

/* Script command 7F67: fade to the second palette ('p': script to run at the end). */
void TutorialOtenko_PaletteFadeFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_PALETTE_FADE);
    otenko->fadeScript = Script_GetKeywordValue('p', 0);
}

/* Script command 7F44: fade back to the normal palette, then signal ('p': script to run at the end). */
void TutorialOtenko_PaletteFadeBackFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    otenko->messageId = Script_GetValue();
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_PALETTE_FADE_BACK);
    otenko->fadeScript = Script_GetKeywordValue('p', 0);
}

/* Script command A3B3. */
void TutorialOtenko_HideFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_HIDE);
}

/* Script command: configure the singleton animation controller. */

/* Show the glowing pose at 'p' x,y,z, default above the player. */
void TutorialOtenko_GlowAtFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    if (Script_SeekToKeyword('p')) {
        otenko->figure.sprite.position.x = Script_GetValue();
        otenko->figure.sprite.position.y = Script_GetValue();
        otenko->figure.sprite.position.z = Script_GetValue();
    } else {
        otenko->figure.sprite.position.x = otenko->owner->body.position.x;
        otenko->figure.sprite.position.y = otenko->owner->body.position.y + 160;
        otenko->figure.sprite.position.z = otenko->owner->body.position.z;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_GLOW);
}

/* Script command D169. */
void TutorialOtenko_BurstFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_BURST);
}

struct TutorialOtenko *TutorialOtenko_GetOrCreate(u32, u32);

/* Script command B50D. */
u8 TutorialOtenko_GetFacingFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return 0;
    }
    return otenko->facing;
}

/* Script command 48B3. */
void TutorialOtenko_SetPriorityFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    otenko->figure.sprite.priority = Script_GetKeywordValue('p', 0);
}

/* Script command 30A3: 'r': mirror the faces that follow (measured: 1 sets the sprite's mirror bit; the demo sets
 * it before flying right and clears it before flying back). */
void TutorialOtenko_SetMirroredFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    if (otenko == 0) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
        if (otenko == 0)
            return;
    }
    otenko->mirrored = Script_GetKeywordValue('r', 0);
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

/* Consume entryPending: true on the first frame of a phase (and clear animationDone). */
static inline u8 TutorialOtenko_TakeEntry(struct TutorialOtenko *p)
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

/* TUTORIAL_OTENKO_MOTION_HOVER: bob in place. */
void TutorialOtenko_Hover(struct TutorialOtenko *p)
{
    TutorialOtenko_TakeEntry(p);
    TutorialOtenko_Bob(p, &p->figure);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* TUTORIAL_OTENKO_MOTION_APPEAR_IN_FIELD: play the appearing animation (1) at half size in the
 * field, then hover with a shadow and run completionScript. */
void TutorialOtenko_AppearInField(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->animation = 1;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 1, 0, p->entranceMirrored);
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_SCREEN_SPACE;
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_ALT_TILE_POOL;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        p->figure.sprite.position.y += 160;
        p->bodyPosition.y = p->figure.sprite.position.y;
        Sound_PlaySong(SE_TUTORIAL_OTENKO_APPEAR);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone) {
        ActorShadow_Enable(p->figure.shadow);
        TutorialOtenko_EnterPhase(p, TUTORIAL_OTENKO_MOTION_HOVER);
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 0, 4, 0);
        if (p->completionScript) {
            u32 script = p->completionScript;
            p->completionScript = 0;
            Script_Call(script, 0);
        }
    }
}

/* TUTORIAL_OTENKO_MOTION_APPEAR_ON_SCREEN: appear at half size in screen space, aiming for the
 * rest corner, then smile and run completionScript. */
void TutorialOtenko_AppearOnScreen(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->targetX = TUTORIAL_OTENKO_REST_X;
        p->targetY = TUTORIAL_OTENKO_REST_Y;
        p->targetZ = 0;
        p->animation = 1;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 1, 0, p->entranceMirrored);
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
        p->figure.sprite.flags |= DISPLAY_SPRITE_SCREEN_SPACE | DISPLAY_SPRITE_ALT_TILE_POOL;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        ActorShadow_Disable(p->figure.shadow);
        Sound_PlaySong(SE_TUTORIAL_OTENKO_APPEAR);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone) {
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_SMILE);
        if (p->completionScript) {
            u32 handle = p->completionScript;
            p->completionScript = 0;
            Script_Call(handle, 0);
        }
    }
}

/* TUTORIAL_OTENKO_MOTION_APPEAR_AT_MARKER: appear on screen over the marker, then fly to rest. */
void TutorialOtenko_AppearAtMarker(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->targetX = TUTORIAL_OTENKO_REST_X;
        p->targetY = TUTORIAL_OTENKO_REST_Y;
        p->targetZ = 0;
        p->animation = 1;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 1, 0, p->entranceMirrored);
        p->flyVariant = 0;
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        TutorialOtenko_ProjectAndClampToScreen(p);
        p->figure.sprite.position.y += 8;
        p->bodyPosition.y = p->figure.sprite.position.y;
        ActorShadow_Disable(p->figure.shadow);
        Sound_PlaySong(SE_TUTORIAL_OTENKO_APPEAR);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone)
        TutorialOtenko_EnterPhase(p, TUTORIAL_OTENKO_MOTION_FLY_TO_REST);
}

/* TUTORIAL_OTENKO_MOTION_APPEAR_AT_MARKER_QUIETLY: the same without the song (the marker played it). */
void TutorialOtenko_AppearAtMarkerQuietly(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->targetX = TUTORIAL_OTENKO_REST_X;
        p->targetY = TUTORIAL_OTENKO_REST_Y;
        p->targetZ = 0;
        p->animation = 1;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 1, 0, p->entranceMirrored);
        p->flyVariant = 0;
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        TutorialOtenko_ProjectAndClampToScreen(p);
        p->figure.sprite.position.y += 8;
        p->bodyPosition.y = p->figure.sprite.position.y;
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone)
        TutorialOtenko_EnterPhase(p, TUTORIAL_OTENKO_MOTION_FLY_TO_REST);
}

/* TUTORIAL_OTENKO_MOTION_SHOW_IN_FIELD: show at once at half size with a shadow and hover. */
void TutorialOtenko_ShowInField(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_SCREEN_SPACE;
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_ALT_TILE_POOL;
        p->figure.sprite.paletteVariant = 64;
        p->figure.sprite.palette = 64;
        p->figure.sprite.position.y += 160;
        p->bodyPosition.y = p->figure.sprite.position.y;
        ActorShadow_Enable(p->figure.shadow);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
        TutorialOtenko_EnterPhase(p, TUTORIAL_OTENKO_MOTION_HOVER);
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 0, 4, 0);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->completionScript) {
        u32 handle = p->completionScript;
        p->completionScript = 0;
        Script_Call(handle, 0);
    }
}

/* TUTORIAL_OTENKO_MOTION_SHOW_AT_REST: show at once full size in screen space and hover; the title
 * demo starts with this (5B01 -s 5, measured). */
void TutorialOtenko_ShowAtRest(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
        p->figure.sprite.flags |= DISPLAY_SPRITE_SCREEN_SPACE | DISPLAY_SPRITE_ALT_TILE_POOL;
        p->figure.sprite.paletteVariant = 127;
        p->figure.sprite.palette = 127;
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_SetControlFlag(p);
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
        TutorialOtenko_EnterPhase(p, TUTORIAL_OTENKO_MOTION_HOVER);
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
    TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_MARKERS, TUTORIAL_OTENKO_MARKERS_AWAY);
    for (i = 0; i < 16; i++) {
        if (p->markers[i].state.control & TUTORIAL_OTENKO_MARKER_ACTIVE)
            TutorialOtenkoMarker_SetCallback(&p->markers[i], TutorialOtenkoMarker_WaitForPlayer);
    }
}

/* TUTORIAL_OTENKO_MOTION_HIDE: hide, release script control and wait at the markers. */
void TutorialOtenko_Hide(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        ScriptUtility_ClearControlFlag();
        ActorShadow_Disable(p->figure.shadow);
        TutorialOtenko_EnterHiddenState(p);
    }
}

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

/* TUTORIAL_OTENKO_MOTION_FLY_TO_REST: 32 frames along a sine-bowed line to the rest corner (y 102,
 * or 92 by day and 75 at night for a marker with a fly variant), then smile. */
void TutorialOtenko_FlyToRest(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->timer = 0;
        p->startX = p->figure.sprite.position.x;
        p->startY = p->figure.sprite.position.y;
        p->startZ = p->figure.sprite.position.z;
        p->animation = 0;
        p->bend = (p->frameCount & 1) ? 1 : -1;
        ActorShadow_Disable(p->figure.shadow);
        if (p->isDaytime && (s8)p->figure.sprite.palette != 127 && (p->figure.sprite.flags & DISPLAY_SPRITE_SCREEN_SPACE))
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
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_SMILE);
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

/* TUTORIAL_OTENKO_MOTION_FLY_TO_POINT: 32 frames along a bowed line to the target, then smile.
 * Measured: from (60,142) to (180,140), x 63, 93, 123, 153, 172, 180 at 8-frame steps. */
void TutorialOtenko_FlyToPoint(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->timer = 0;
        p->startX = p->figure.sprite.position.x;
        p->startY = p->figure.sprite.position.y;
        p->startZ = p->figure.sprite.position.z;
        p->deltaX = p->targetX - p->figure.sprite.position.x;
        p->deltaY = p->targetY - p->figure.sprite.position.y;
        p->animation = 0;
        p->bend = (p->frameCount & 1) ? 1 : -1;
        ActorShadow_Disable(p->figure.shadow);
        if ((s8)p->figure.sprite.palette != 127 && (p->figure.sprite.flags & DISPLAY_SPRITE_SCREEN_SPACE))
            p->scaleFn = TutorialOtenko_GrowToFullSize;
    }
    p->heading = Math_Atan2(p->targetX - p->figure.sprite.position.x, p->targetY - p->figure.sprite.position.y);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->timer++ > 31) {
        p->figure.sprite.position.x = p->targetX;
        p->figure.sprite.position.y = p->targetY;
        TutorialOtenko_SetState(p, TUTORIAL_OTENKO_MODE_EXPRESSION, TUTORIAL_OTENKO_EXPRESSION_SMILE);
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
    if (p->oldMode == TUTORIAL_OTENKO_MODE_EXPRESSION && p->mode == TUTORIAL_OTENKO_MODE_EXPRESSION) {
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

/* TUTORIAL_OTENKO_MOTION_WALK_TO_TARGET: walk toward the target in the 8-way walking animation
 * (a 500th of a sine step a frame), rising or sinking 7 a frame to its height, then face
 * targetFacing and run completionScript. */
void TutorialOtenko_WalkToTarget(struct TutorialOtenko *p)
{
    s32 dx, dz, adx, adz;

    dx = p->targetX - p->figure.sprite.position.x;
    dz = p->targetZ - p->figure.sprite.position.z;
    p->heading = Math_Atan2(dx, dz);

    if (TutorialOtenko_TakeEntry(p)) {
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

/* TUTORIAL_OTENKO_MOTION_PALETTE_FADE: animation 11 while the palette fades. */
void TutorialOtenko_PaletteFade(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

/* TUTORIAL_OTENKO_MOTION_PALETTE_FADE_BACK: animation 19 while the palette fades back. */
void TutorialOtenko_PaletteFadeBack(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->animation = 19;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 19, 0, 0);
        ActorShadow_Enable(p->figure.shadow);
        p->paletteFn = TutorialOtenkoPalette_BeginReverseFade;
    }
    if (p->paletteFn)
        p->paletteFn(p);
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
}

/* TUTORIAL_OTENKO_MOTION_SIGNAL: animation 18; when it ends run fadeScript and hold its first frame. */
void TutorialOtenko_Signal(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

/* TUTORIAL_OTENKO_MOTION_GLOW: animation 12 in the glow palette, drawn behind everything. */
void TutorialOtenko_Glow(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->animation = 12;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 12, 0, 0);
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_GLOW);
        DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
        p->figure.sprite.priority = 3;
        p->figure.sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
    }
}

s32 Mod(s32, s32);

void ImpactBurst_EmitBurst(void *, s32, s32, s32, s32, s32, s32, s32);

void ImpactParticleGroup_SpawnRadial(s32, s32, void *, s32, s32, s32, s32, s32, s32, s32, s32);

/* TUTORIAL_OTENKO_MOTION_BURST: blink, each blink one frame quicker (15 down to 0), then a ring of
 * bursts and particles, and hide. */
void TutorialOtenko_BlinkAndBurst(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->animation = 13;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 13, 0, 0);
        AnimData_SelectPaletteBank(p->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_GLOW);
        DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
        p->blinkTimer = 0;
        p->blinkInterval = 15;
    }
    if (Mod(++p->blinkTimer, p->blinkInterval) == 0) {
        p->blinkTimer = 0;
        if (p->figure.sprite.flags & DISPLAY_SPRITE_HIDDEN)
            p->figure.sprite.flags &= ~DISPLAY_SPRITE_HIDDEN;
        else
            p->figure.sprite.flags |= DISPLAY_SPRITE_HIDDEN;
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

/* TUTORIAL_OTENKO_EXPRESSION_NONE. */
void TutorialOtenko_ExpressionNone(void)
{
}

/* Faces (TUTORIAL_OTENKO_MODE_EXPRESSION): on entry start animation phase + 1 where the last
 * face left off and arm the idle wait; then run idleFn and bob. Smile is animation 2. */
void TutorialOtenko_Smile(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

void TutorialOtenko_Talk(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

void TutorialOtenko_Grin(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

void TutorialOtenko_Stern(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

/* The doze bobs slower: one pixel every fifth frame, up for frames 0, 1, 6, 7 of eight. */
void TutorialOtenko_Doze(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

void TutorialOtenko_Worry(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

void TutorialOtenko_Dismay(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

void TutorialOtenko_Surprise(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

/* TUTORIAL_OTENKO_EXPRESSION_VANISH: animation 10 (Otenko becomes a ball of light, measured) with
 * its song; then hide. */
void TutorialOtenko_Vanish(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
        p->animation = 10;
        Anim_SetSequence(&p->figure.anim, p->figure.animationTable, 10, 0, p->mirrored);
        ActorShadow_Disable(p->figure.shadow);
        Sound_PlaySong(SE_TUTORIAL_OTENKO_VANISH);
    }
    p->animationDone = DisplaySequence_StepSprite(&p->figure.sprite, &p->figure.anim);
    if (p->animationDone) {
        if (p->releaseControl)
            ScriptUtility_ClearControlFlag();
        TutorialOtenko_EnterHiddenState(p);
    }
}

/* TUTORIAL_OTENKO_EXPRESSION_GROW: bob and scale up one step a frame to full size. */
void TutorialOtenko_Grow(struct TutorialOtenko *p)
{
    /* the sprite's scale bytes, which this struct names palette fields */
    s32 scaleX, scaleY;
    if (TutorialOtenko_TakeEntry(p))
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

/* TUTORIAL_OTENKO_EXPRESSION_SHRINK: bob and scale down one step a frame to half size (64). */
void TutorialOtenko_Shrink(struct TutorialOtenko *p)
{
    /* the sprite's scale bytes, which this struct names palette fields */
    s32 scaleX, scaleY;
    if (TutorialOtenko_TakeEntry(p))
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

/* TUTORIAL_OTENKO_EXPRESSION_FADE: animation 11 with the palette fade, holding its first frame. */
void TutorialOtenko_FadeExpression(struct TutorialOtenko *p)
{
    if (TutorialOtenko_TakeEntry(p)) {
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

/* TUTORIAL_OTENKO_MODE_INACTIVE. */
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

/* TUTORIAL_OTENKO_MODE_EXPRESSION: run the face handler. */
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
/* Script command A3AA. */
void TutorialOtenko_PlaceMarkerFromScript(void)
{
    struct Vec position;
    struct TutorialOtenko *otenko = gTutorialOtenko;
    s32 i, j;

    if (!otenko) {
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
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
                TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MARKERS, TUTORIAL_OTENKO_MARKERS_PLACED);
                TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_WaitForPlayer);
                break;
            case 1:
                state->control |= TUTORIAL_OTENKO_MARKER_GLOWING;
                state->paletteBank = 104;
                TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MARKERS, TUTORIAL_OTENKO_MARKERS_GLOWING);
                TutorialOtenkoMarker_SetCallback(marker, TutorialOtenkoMarker_Glow);
                break;
            case 2:
                state->control |= TUTORIAL_OTENKO_MARKER_SWITCH;
                state->paletteBank = 107;
                marker->sprite.frame = 1;
                TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MARKERS, TUTORIAL_OTENKO_MARKERS_PLACED);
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

/* Script command 5B01: place and start Otenko. Positional: his name (message id). Keywords:
 * 'r' mirror the entrance, 'A' control flag, 'p' x,y,z (default the player), 'c' completion
 * script, 's' entrance: 0 none, 1 appear in field, 2 appear on screen, 3 appear at marker,
 * 4 show in field, 5 show at rest. The title demo: -p 60,140,0 -s 5 (measured). */
void TutorialOtenko_SetupFromScript(void)
{
    struct TutorialOtenko *otenko = gTutorialOtenko;
    struct DisplaySequenceSprite *obj;
    if (!otenko)
        otenko = TutorialOtenko_GetOrCreate(TUTORIAL_OTENKO_DEFAULT_NAME, 0);
    obj = &otenko->figure.sprite;
    AnimData_SelectPaletteBank(otenko->figure.graphics.header, TUTORIAL_OTENKO_PALETTE_NORMAL);
    otenko->figure.sprite.priority = 0;
    otenko->mirrored = 0;
    otenko->messageId = Script_GetValue();
    otenko->entranceMirrored = Script_GetKeywordValue('r', 0);
    otenko->controlFlag = Script_GetKeywordValue('A', 0);
    if (Script_SeekToKeyword('p')) {
        obj->position.x = otenko->bodyPosition.x = Script_GetValue();
        obj->position.y = otenko->bodyPosition.y = Script_GetValue();
        obj->position.z = otenko->bodyPosition.z = Script_GetValue();
    } else {
        obj->position.x = otenko->bodyPosition.x = otenko->owner->body.position.x;
        obj->position.y = otenko->bodyPosition.y = otenko->owner->body.position.y;
        obj->position.z = otenko->bodyPosition.z = otenko->owner->body.position.z;
    }
    if (Script_SeekToKeyword('c'))
        otenko->completionScript = (void *)Script_GetValue();
    otenko->entrance = Script_GetKeywordValue('s', 0);
    if (gSunClock.phase != SUN_PHASE_NIGHT && gSunClock.phase != SUN_PHASE_PRE_SUNRISE &&
        gSunClock.phase != SUN_PHASE_POST_SUNSET)
        otenko->isDaytime = 1;
    else
        otenko->isDaytime = 0;
    ActorShadow_Disable(otenko->figure.shadow);
    otenko->figure.sprite.flags |= DISPLAY_SPRITE_HIDDEN;
    switch (otenko->entrance) {
        case 0:
            TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_INACTIVE, 0);
            break;
        case 1:
            TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_APPEAR_IN_FIELD);
            break;
        case 2:
            TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_APPEAR_ON_SCREEN);
            break;
        case 3:
            TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_APPEAR_AT_MARKER);
            break;
        case 4:
            TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_SHOW_IN_FIELD);
            break;
        case 5:
            TutorialOtenko_SetState(otenko, TUTORIAL_OTENKO_MODE_MOTION, TUTORIAL_OTENKO_MOTION_SHOW_AT_REST);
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

/* Task init: link gTutorialOtenko, load the sprite (97D3) and animation table (922E), copy the
 * two palettes for fading, hide the sixteen markers, aim at the rest corner. */
s32 TutorialOtenko_Init(void *task)
{
    struct TutorialOtenko *p = task;
    struct DisplaySequenceSprite *obj;
    void *shadow;
    const u16 *palette, *src;
    u16 *dst;
    s32 i;
    u32 mask;
    gTutorialOtenko = task;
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

/* Script command 184D. */
void TutorialOtenko_RemoveFromScript(void)
{
    Task_Kill(gTutorialOtenko);
}

struct TutorialOtenko *Task_Create(u32, u32);

void Task_SetCallbacks(void *, void (*)(void *), void (*)(void *));

s32 TutorialOtenko_Init(void *);

/* Script command 8AAB (and every command when Otenko is missing): return Otenko, creating the
 * task with MESSAGE_ID as his name if there is none. */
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

/* 0 by day (post-sunrise to pre-sunset), 1 at night and dawn and dusk, -1 otherwise. */
s32 TimeDisplay_GetLightPhaseGroup(void)
{
    s32 group;
    switch (SunClock_GetPhase()) {
        case SUN_PHASE_POST_SUNRISE:
        case SUN_PHASE_DAY:
        case SUN_PHASE_PRE_SUNSET:
            group = 0;
            break;
        case SUN_PHASE_PRE_SUNRISE:
        case SUN_PHASE_POST_SUNSET:
        case SUN_PHASE_NIGHT:
            group = 1;
            break;
        default:
            group = -1;
            break;
    }
    return group;
}

u32 SunClock_GetPackedDate(void);

void Clock_UnpackDate(u32 *, u32 *, u32 *, u32);

u32 TimeDisplay_GetCurrentMonth(void)
{
    u32 year;
    u32 month;
    u32 day;
    Clock_UnpackDate(&year, &month, &day, SunClock_GetPackedDate());
    return month;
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
