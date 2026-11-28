#include "global.h"

#include "bosses/vanargand/scene_departure_display.h"

static inline u32 StepPlayback(struct DepartureDrawable *owner, struct DisplaySequenceState *frames)
{
    struct DisplaySequenceState *state = frames;
    return PlayerCue_StepSequenceEnded(&owner->sprite, state);
}

void VanargandHead_InitDisplaySprites(struct DepartureActor *actor)
{
    struct DepartureDrawable *foreground = &actor->foreground;
    struct DepartureDrawable *accent = &actor->accent;
    struct DisplaySequenceState *state;

    AnimData_Load(&actor->foregroundGraphics, actor->effectResource);
    AnimData_SelectPaletteBank(&actor->foregroundGraphics, 3);
    CpuSet(actor->foregroundGraphics.paletteData, actor->foregroundPalette, 0x10);
    actor->foregroundGraphics.paletteData = actor->foregroundPalette;
    Sprite_Init(foreground, &actor->foregroundGraphics, 0x11);
    foreground->sprite.priority = 1;
    foreground->sequenceId = 0;
    state = &foreground->sequence;
    Anim_SetSequence(state, actor->sequenceResource, 0, 0, 0);
    StepPlayback(foreground, state);
    foreground->sprite.position.x = 0;
    foreground->sprite.position.y = 0;
    foreground->sprite.position.z = 0;
    {
        struct DisplaySequenceState *accentState;
        AnimData_Load(&actor->accentGraphics, actor->effectResource);
        AnimData_SelectPaletteBank(&actor->accentGraphics, 2);
        CpuSet(actor->accentGraphics.paletteData, actor->accentPalette, 0x10);
        actor->accentGraphics.paletteData = actor->accentPalette;
        Sprite_Init(accent, &actor->accentGraphics, 0x11);
        accent->sprite.priority = 1;
        accent->sequenceId = 4;
        accentState = &accent->sequence;
        Anim_SetSequence(accentState, actor->sequenceResource, 4, 0, 0);
        StepPlayback(accent, accentState);
        accent->sprite.position.x = 0;
        accent->sprite.position.y = 0;
        accent->sprite.position.z = 0;
    }
}
