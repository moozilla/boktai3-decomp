#include "system/clock/sun_clock_state.h"
#include "effects/palette/palette_controller.h"
#include "engine/video/palette_resource.h"
#include "engine/video/render.h"
/* Palette_ClearActiveController: zeroes gPaletteController (the active controller pointer); identical body to the task's destroy callback Palette_Destroy */
/* Palette_NoOpCallback: empty stub with no identified caller or callee; placeholder callback body */
/* Palette_SetBlendFromScript: reads the 'r' script keyword and forwards it to Palette_SetBlend */

void Palette_SetPendingFlags(struct PaletteController *p, u32 x)
{
    p->pending |= x;
}

void Palette_ClearPendingFlags(struct PaletteController *p, u32 x)
{
    p->pending &= ~x;
}

u32 Palette_TestPendingFlags(struct PaletteController *p, u32 x)
{
    return p->pending & x;
}

u16 *Palette_GetColorSet(struct PaletteController *p, u32 set, u32 slot)
{
    return p->colorSets[set][slot];
}

void Palette_ClearActiveController(void)
{
    gPaletteController = 0;
}

static inline void copy32(const void *source, void *dest, s32 size)
{
    CpuSet(source, dest, (size / 4 & 0x1fffff) | 0x04000000);
}

void Palette_BlendRange(u16 *dest, const u16 *source, const u16 *target, u32 amount, s32 first,
                        s32 end)
{
    u32 inverse;
    s32 count;
    s32 i;

    amount >>= 1;
    inverse = 32 - amount;
    count = end - first;
    if (count == 0)
        return;
    if (amount >= 32) {
        const u16 *to = target + first;

        dest += first;
        copy32(to, dest, count * 2);
    } else {
        const u16 *a = source + first;
        const u16 *b = target + first;
        u16 *out = dest + first;

        for (i = 0; i < count; i++) {
            u32 fromRB = *a & 0x7C1F;
            u32 fromG = *a & 0x03E0;
            u32 to = *b;
            u32 rb = ((to & 0x7C1F) * amount + inverse * fromRB) & 0xF83E0;
            u32 g = ((to & 0x03E0) * amount + inverse * fromG) & 0x7C00;

            *out = (rb | g) >> 5;
            a++;
            b++;
            out++;
        }
    }
}

void Palette_ScaleRange(u16 *dest, const u16 *source, u32 brightness, s32 first, s32 end)
{
    s32 count;
    s32 i;

    brightness >>= 1;
    count = end - first;
    if (count == 0)
        return;
    if (brightness >= 32) {
        u16 *to;

        source += first;
        to = dest + first;
        copy32(source, to, count * 2);
    } else {
        const u16 *in = source + first;
        u16 *out = dest + first;

        if (count > 0) {
            u32 rbMask = 0x7C1F, rbProduct = 0xF83E0;

            for (i = count; i != 0; i--) {
                u32 color = *in;
                u32 rb = ((color & rbMask) * brightness) & rbProduct;
                u32 g = ((color & 0x03E0) * brightness) & 0x7C00;

                *out = (rb | g) >> 5;
                in++;
                out++;
            }
        }
    }
}

void Palette_GetStateBlendIndices(u16 *, u16 *);

void Palette_PickTransitionColors(struct PaletteController *p, struct PaletteTransition *t)
{
    u16 from, to;

    Palette_GetStateBlendIndices(&from, &to);
    t->from = p->colorSets[PALETTE_SET_VARIANT][from];
    t->to = p->colorSets[PALETTE_SET_VARIANT][to];
}

s32 Palette_GetBrightnessThreshold(void)
{
    if (gSunClock.phase >= SUN_PHASE_POST_SUNRISE && gSunClock.phase <= SUN_PHASE_PRE_SUNSET)
        return 0x20;
    return 0x40;
}

void Palette_BrightnessIdle(struct PaletteTransition *t)
{
    t->brightness = 0;
    if (t->callback != 0) {
        Script_Call(t->callback, 0);
        t->callback = 0;
    }
}

void Palette_BrightnessFadeIn(struct PaletteTransition *t)
{
    if (t->brightness < Palette_GetBrightnessThreshold()) {
        t->brightness += 4;
    } else {
        t->brightness = Palette_GetBrightnessThreshold();
        t->mode = 2;
    }
}

void Palette_BrightnessHold(struct PaletteTransition *t)
{
    s32 distance = abs(t->brightness - Palette_GetBrightnessThreshold());

    if (t->brightness < Palette_GetBrightnessThreshold())
        t->brightness += distance > 8 ? 8 : distance;
    else if (t->brightness > Palette_GetBrightnessThreshold())
        t->brightness -= distance > 8 ? 8 : distance;
    else
        t->brightness = Palette_GetBrightnessThreshold();
    if (t->callback != 0) {
        Script_Call(t->callback, 0);
        t->callback = 0;
    }
}

void Palette_BrightnessFadeOut(struct PaletteTransition *t)
{
    if (t->brightness > 1) {
        t->brightness -= 2;
    } else {
        t->brightness = 0;
        t->mode = 0;
    }
}

void Palette_BlendTransitionColors(struct PaletteController *p, struct PaletteTransition *t)
{
    u16 *colors = p->blendBuffer;

    Palette_BlendRange(colors, t->from, t->to, t->level, 0, 0xD0);
    p->current = colors;
    p->dirty = 1;
}

void Palette_BlendOverlay(struct PaletteController *p, struct PaletteTransition *t)
{
    u16 *source;
    u16 *colors;

    if (p->flags & 1)
        source = p->blendBuffer;
    else if (p->flags & 8)
        source = p->palettes[p->selected];
    else
        source = Palette_GetColorSet(p, PALETTE_SET_SOURCE, p->selected);
    colors = p->effectBuffer;
    Palette_BlendRange(colors, source, t->colors, t->brightness, 0, 0xD0);
    p->current = colors;
    p->dirty = 1;
}

void Palette_BuildOverlayColors(struct PaletteController *p, struct PaletteTransition *t)
{
    Palette_ScaleRange(t->colors, Palette_GetColorSet(p, PALETTE_SET_SOURCE, 2), 0x32, 0, 0xD0);
}

void Palette_AdvanceTransitionBlend(struct PaletteController *p, struct PaletteTransition *t)
{
    Palette_BlendTransitionColors(p, t);
    t->level++;
    if (t->level > 0x3f)
        t->level = 0x40;
}

void Palette_ApplyOverlayBlend(struct PaletteController *p, struct PaletteTransition *t)
{
    Palette_BlendOverlay(p, t);
}

void Palette_ResetTransition(struct PaletteController *p)
{
    struct PaletteTransition *t = &p->transition;
    Palette_PickTransitionColors(p, t);
    t->level = 0x40;
    Palette_BuildOverlayColors(p, t);
    Palette_BlendTransitionColors(p, t);
}

void Palette_NoOpCallback(void)
{
}

void Palette_UpdateOscillation(struct PaletteController *p)
{
    struct PaletteWave *w = &p->wave;
    if (w->delay == 0) {
        if (++w->timer >= w->period) {
            w->timer = 0;
            w->value += w->step;
            if (w->value <= 0) {
                w->value = 0;
                w->step = -w->step;
                w->delay = w->lowDelay;
            } else if (w->value >= 64) {
                w->value = 64;
                w->step = -w->step;
                w->delay = w->highDelay;
            }
            w->dirty = 1;
            w->phase = 0;
        }
    } else
        w->delay--;
    p->blend = w->value;
}

s32 Div(s32, s32);

void Palette_UpdateBlendSlide(struct PaletteController *p)
{
    struct PaletteSlide *slide = &p->slide;
    s32 time = slide->time;

    if (time == 0) {
        slide->value = slide->start;
        slide->time++;
    } else if (slide->duration == 0 || time >= slide->duration) {
        slide->value = slide->target;
    } else {
        slide->value =
            Div(slide->start * (slide->duration - time) + time * slide->target, slide->duration);
        slide->time++;
    }
    p->blend = slide->value;
}

void Palette_InitBlendSlide(struct PaletteController *p)
{
    struct PaletteSlide *s = &p->slide;
    s->start = 0x40;
    s->target = 0x40;
    s->value = 0x40;
    s->time = 0;
    s->duration = 0;
}

void Palette_BlendVariants(struct PaletteController *p)
{
    s32 i;

    if (p->blend == 0) {
        for (i = 0; i < 4; i++) {
            if (p->colorSets[PALETTE_SET_SOURCE][i])
                CpuSet(p->colorSets[PALETTE_SET_SOURCE][i], p->palettes[i], 0x04000080);
        }
    } else if (p->blend == 64) {
        for (i = 0; i < 4; i++) {
            if (p->colorSets[PALETTE_SET_DESTINATION][i])
                CpuSet(p->colorSets[PALETTE_SET_DESTINATION][i], p->palettes[i], 0x04000080);
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (p->colorSets[PALETTE_SET_SOURCE][i] && p->colorSets[PALETTE_SET_DESTINATION][i])
                Palette_BlendRange(p->palettes[i], p->colorSets[PALETTE_SET_SOURCE][i],
                                   p->colorSets[PALETTE_SET_DESTINATION][i], p->blend, 0, 208);
        }
    }
    p->current = p->palettes[p->selected];
    p->dirty = 1;
}

void Palette_SetVariantsFromSource(struct PaletteController *p)
{
    s32 i;

    for (i = 0; i < 4; i++)
        p->colorSets[PALETTE_SET_VARIANT][i] = p->colorSets[PALETTE_SET_SOURCE][i];
}

void Palette_SetVariantsFromPalettes(struct PaletteController *p)
{
    s32 i;

    for (i = 0; i < 4; i++)
        p->colorSets[PALETTE_SET_VARIANT][i] = p->palettes[i];
    Palette_PickTransitionColors(p, &p->transition);
}

s32 Weather_IsActive(void);

static void (*sPaletteModeCallbacks[])(struct PaletteTransition *) = {
    Palette_BrightnessIdle,
    Palette_BrightnessFadeIn,
    Palette_BrightnessHold,
    Palette_BrightnessFadeOut,
};

void Palette_ApplyFrame(struct PaletteController *p)
{
    struct PaletteTransition *t = &p->transition;
    if (p->flags & 8) {
        if (p->flags & 2)
            Palette_UpdateOscillation(p);
        else
            Palette_UpdateBlendSlide(p);
        if (p->blend != p->previousBlend)
            Palette_SetPendingFlags(p, 7);
    }
    if (p->flags & 1) {
        if (gSunClock.phase != p->previousPhase) {
            Palette_PickTransitionColors(p, t);
            t->level = 0;
        }
        if (t->level <= 63)
            Palette_SetPendingFlags(p, 6);
    } else
        Palette_ClearPendingFlags(p, 2);
    if (Weather_IsActive() || (p->flags & 16)) {
        Callback_InvokeActor(t, sPaletteModeCallbacks[t->mode]);
        if (t->brightness != t->previousBrightness)
            Palette_SetPendingFlags(p, 4);
    } else
        Palette_ClearPendingFlags(p, 4);
    if (Palette_TestPendingFlags(p, 1))
        Palette_BlendVariants(p);
    if (Palette_TestPendingFlags(p, 2))
        Palette_AdvanceTransitionBlend(p, t);
    if (Palette_TestPendingFlags(p, 4))
        Palette_ApplyOverlayBlend(p, t);
    if (p->current) {
        if (p->flags & 32)
            CpuSet(p->current, p->hardware, 0x04000060);
        else
            CpuSet(p->current, p->hardware, 0x04000068);
    }
}

s32 Palette_Update(struct PaletteController *p)
{
    struct PaletteTransition *t = &p->transition;
    p->current = 0;
    p->pending = 0;
    p->dirty = 0;
    Palette_ApplyFrame(p);
    p->previousBlend = p->blend;
    t->previousBrightness = t->brightness;
    p->previousPhase = gSunClock.phase;
}

u32 Palette_Destroy(void)
{
    gPaletteController = 0;
}

static inline u16 blendEnabled(struct PaletteController *p)
{
    return p->flags & 8;
}

s32 Palette_InitializeFromScript(struct PaletteController *p)
{
    struct PaletteTransition *t = &p->transition;
    struct PaletteWave *w = &p->wave;
    s32 i;
    gPaletteController = p;
    p->pending = 0;
    t->callback = 0;
    p->hardware = gBgPaletteBuffer;
    gBgFadeLevel = 64;
    gBgFadeApplied = 64;
    gBgFadeColor = 0x1084;
    gBgFadeBankMask = 0;
    p->flags = Script_GetKeywordValue('f', 0);
    if (Script_SeekToKeyword('p')) {
        for (i = 0; Script_GetPc() && i < 4; i++) {
            s32 resource = Script_GetValue();

            if (resource != 0x30)
                p->colorSets[PALETTE_SET_SOURCE][i] =
                    ((struct PaletteResource *)ScriptProc_Start(0x92B3, resource))->banks[0];
            else
                p->colorSets[PALETTE_SET_SOURCE][i] = 0;
        }
    }
    if (Script_SeekToKeyword('d')) {
        for (i = 0; Script_GetPc() && i < 4; i++) {
            s32 resource = Script_GetValue();

            if (resource != 0x30)
                p->colorSets[PALETTE_SET_DESTINATION][i] =
                    ((struct PaletteResource *)ScriptProc_Start(0x92B3, resource))->banks[0];
            else
                p->colorSets[PALETTE_SET_DESTINATION][i] = 0;
        }
    }
    if (p->flags & 8) {
        Palette_SetVariantsFromPalettes(p);
    } else {
        Palette_SetVariantsFromSource(p);
    }
    p->blend = 0;
    p->selected = Script_GetKeywordValue('c', 0);
    p->current = p->colorSets[PALETTE_SET_SOURCE][p->selected];
    Palette_InitBlendSlide(p);
    if (p->flags & 2) {
        p->flags |= 8;
        if (Script_SeekToKeyword('a')) {
            w->period = Script_GetValue();
            w->step = Script_GetValue();
            w->unused9 = Script_GetValue();
            w->unusedC = Script_GetValue();
            w->lowDelay = Script_GetValue();
            w->highDelay = Script_GetValue();
        } else {
            w->period = 4;
            w->step = 2;
            w->unused9 = 8;
            w->unusedC = 0xFFFF;
            w->lowDelay = 32;
            w->highDelay = 0;
        }
        w->timer = 0;
        w->value = 0;
        w->phase = 0;
    }
    if (p->flags & 1) {
        Palette_ResetTransition(p);
    }
    if (blendEnabled(p) && (p->flags & 2)) {
        Palette_BlendVariants(p);
    }
    if (p->flags & 1) {
        Palette_BlendTransitionColors(p, t);
    }
    if (p->current) {
        CpuSet(p->current, p->hardware, 0x04000068);
    }
    p->previousPhase = gSunClock.phase;
    t->mode = 0;
    return 0;
}

struct PaletteController *Palette_GetOrCreate(void)
{
    struct PaletteController *p;

    if (gPaletteController != 0)
        return gPaletteController;
    p = Task_Create(11, sizeof(*p));
    if (p) {
        Task_SetCallbacks(p, Palette_Update, Palette_Destroy);
        if (Palette_InitializeFromScript(p) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

void Palette_SetBrightnessMode(u32 v)
{
    if (gPaletteController) {
        struct PaletteTransition *t = &gPaletteController->transition;
        t->mode = v;
    }
}

u8 Palette_IsDirty(void)
{
    if (gPaletteController == 0)
        return 0;
    return gPaletteController->dirty;
}

void Palette_SetBlend(u32 v)
{
    if (gPaletteController) {
        gPaletteController->blend = v;
    }
}

void Palette_SetBlendFromScript(void)
{
    Palette_SetBlend(Script_GetKeywordValue('r', 0));
}

void Palette_ReplaceResource(u32 set, u32 slot, u32 resource, u32 flags)
{
    struct PaletteController *p = gPaletteController;

    if (p) {
        u16 id = resource;
        u16 *colors = ((struct PaletteResource *)ScriptProc_Start(0x92B3, id))->banks[0];

        p->colorSets[set][slot] = colors;
        if (flags & 1) {
            if (p->flags & 1) {
                u16 from, to;

                Palette_GetStateBlendIndices(&from, &to);
                if (from == 2)
                    Palette_BuildOverlayColors(p, &p->transition);
                Palette_ResetTransition(p);
            }
            if (p->flags & 8)
                Palette_SetVariantsFromPalettes(p);
            else
                Palette_SetVariantsFromSource(p);
            p->previousBlend = -1;
            p->previousPhase = -1;
        }
    }
}

void Palette_ReplaceResourceFromScript(void)
{
    if (gPaletteController != 0) {
        s32 set = Script_GetKeywordValue('s', 0);
        s32 slot = Script_GetKeywordValue('i', 0);
        s32 resource = Script_GetKeywordValue('n', 0);
        s32 flags = Script_GetKeywordValue('f', 0);

        Palette_ReplaceResource(set, slot, resource, flags);
    }
}

void Palette_StartSlide(u32 start, u32 target, u32 duration)
{
    struct PaletteController *p = gPaletteController;

    if (p != 0) {
        struct PaletteSlide *slide = &p->slide;

        slide->start = start;
        slide->target = target;
        slide->value = start;
        slide->time = 0;
        slide->duration = duration;
        p->flags |= 0xC;
        Palette_SetVariantsFromPalettes(p);
    }
}

void Palette_StartSlideFromScript(void)
{
    s32 start = Script_GetKeywordValue('s', 0);
    s32 target = Script_GetKeywordValue('a', 0);
    s32 duration = Script_GetKeywordValue('t', 0);

    Palette_StartSlide(start, target, duration);
}

void Palette_SetBrightnessFromScript(void)
{
    struct PaletteController *p = gPaletteController;
    if (p) {
        struct PaletteTransition *t = &p->transition;
        s32 enabled = Script_GetKeywordValue('n', 0);
        u8 immediate = Script_SeekToKeyword('q') != 0;
        s32 callback = Script_GetKeywordValue('p', 0);
        p->transition.callback = 0;
        if (!(p->flags & 16)) {
            p->flags |= 16;
            if (t->mode == 0) {
                t->brightness = 0;
                t->previousBrightness = 0;
            }
        }
        p->flags |= 16;
        if (enabled) {
            if (immediate) {
                t->mode = 2;
                t->brightness = Palette_GetBrightnessThreshold();
            } else if (t->mode == 1) {
                t->callback = callback;
                return;
            } else if (t->mode != 2) {
                t->mode = 1;
                t->callback = callback;
                return;
            }
        } else if (immediate) {
            t->mode = 0;
            t->brightness = 0;
            p->flags &= ~16;
        } else if (t->mode != 0) {
            if (t->mode != 3)
                goto fadeOut;
            goto waiting;
        }
        if (callback) {
            Script_Call(callback, 0);
        }
        return;
    fadeOut:
        t->mode = 3;
    waiting:
        t->callback = callback;
    }
}

u32 Palette_GetTransitionLevel(void)
{
    return gPaletteController ? gPaletteController->transition.level : 0x40;
}

u32 Palette_GetBrightness(void)
{
    struct PaletteController *p = gPaletteController;
    u32 brightness;

    if (p) {
        struct PaletteTransition *t = &p->transition;

        brightness = t->brightness;
    } else {
        brightness = 0;
    }
    return brightness;
}
