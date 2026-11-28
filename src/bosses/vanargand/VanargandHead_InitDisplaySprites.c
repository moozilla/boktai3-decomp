#include "global.h"

#include "bosses/vanargand/scene_departure_display.h"

static inline u32 StepPlayback(struct DepartureDrawable *owner, struct DisplaySequenceState *frames,
                               u32 one)
{
    struct DisplaySequenceState *state = frames;
    return PlayerCue_StepSequenceEndedWithFirstFlipMask(&owner->sprite, state, one);
}

void VanargandHead_InitDisplaySprites(struct DepartureActor *p)
{
    struct DepartureDrawable *foreground = &p->foreground;
    struct DepartureDrawable *accent = &p->accent;
    struct DisplaySequenceState *state;
    u32 zero, one, z;
    AnimData_Load(&p->foregroundGraphics, p->effectResource);
    AnimData_SelectPaletteBank(&p->foregroundGraphics, 3);
    {
        const void **palA = &p->foregroundGraphics.paletteData;
        CpuSet(*palA, p->foregroundPalette, 0x10);
        *palA = p->foregroundPalette;
    }
    Sprite_Init(foreground, &p->foregroundGraphics, 0x11);
    z = 0;
    one = 1;
    foreground->sprite.priority = one;
    foreground->sequenceId = z;
    state = &p->foreground.sequence;
    Anim_SetSequence(state, p->sequenceResource, 0, 0, 0);
    StepPlayback(foreground, state, one);
    zero = 0;
    foreground->sprite.position.x = zero;
    foreground->sprite.position.y = zero;
    foreground->sprite.position.z = zero;
    {
        struct DisplaySequenceState *accentState;
        AnimData_Load(&p->accentGraphics, p->effectResource);
        AnimData_SelectPaletteBank(&p->accentGraphics, 2);
        {
            const void **palB = &p->accentGraphics.paletteData;
            CpuSet(*palB, p->accentPalette, 0x10);
            *palB = p->accentPalette;
        }
        Sprite_Init(accent, &p->accentGraphics, 0x11);
        accent->sprite.priority = 1;
        accent->sequenceId = 4;
        accentState = &accent->sequence;
        Anim_SetSequence(accentState, p->sequenceResource, 4, 0, zero);
        StepPlayback(accent, accentState, 1);
        accent->sprite.position.x = 0;
        accent->sprite.position.y = 0;
        accent->sprite.position.z = 0;
    }
}
