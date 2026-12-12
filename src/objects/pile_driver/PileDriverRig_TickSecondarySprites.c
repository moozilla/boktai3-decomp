#include "objects/pile_driver/pile_driver_rig.h"

static inline s32 scale12(s32 v)
{
    return v >= 0 ? v >> 12 : -((-v) >> 12);
}

static inline s32 scale3(s32 v)
{
    return v >= 0 ? v >> 3 : -((-v) >> 3);
}

static inline s32 scale5(s32 v)
{
    return v >= 0 ? v >> 5 : -((-v) >> 5);
}

static inline void PileDriverRig_AnimateSecondary(struct SceneRigSprite *sprite)
{
    struct DisplaySequenceState *state = &sprite->sequence;
    const u16 *command = state->commands + state->index;

    sprite->frame = *command >> 6;
    {
        u8 flipX = state->flags & 1;
        u32 commandFlips =
            DisplaySequence_MaskCommand(DisplaySequence_ReadCommand(command), 0x30) >> 4;
        if (flipX != (commandFlips & 1))
            sprite->flags |= 4;
        else
            sprite->flags &= ~4;
    }
    {
        u8 flipY = state->flags & 2;
        u32 commandFlips =
            DisplaySequence_MaskCommand(DisplaySequence_ReadCommand(command), 0x30) >> 4;
        if (flipY != (commandFlips & 2))
            sprite->flags |= 8;
        else
            sprite->flags &= ~8;
    }

    if (++state->elapsed >= state->duration) {
        s32 delay;
        DisplaySequence_SelectNext(state);
        command = state->commands + state->index;
        state->frameWeight = DisplaySequence_MaskCommand(DisplaySequence_ReadCommand(command), 15);
        delay = (state->frameWeight * (s32)state->speed) >> 6;
        state->duration = delay;
        if (!(delay & 255))
            state->duration = 1;
    }
}

// Places the six secondary sprites on a line from the rig's origin to its position (each
// a fixed blend of the two, lifted by the rig's height), circling it with a radius that
// grows along the chain, then steps each sprite's sequence.
void PileDriverRig_TickSecondarySprites(struct PileDriverRig *rig, u32 palette)
{
    s32 i;
    for (i = 0; i < 6; i++) {
        s32 amplitude = i * 4 + 24;
        struct SceneRigSprite *sprite = &rig->secondary[i];
        struct SceneRigSprite *output = sprite;
        struct ContactPosition base;
        s32 near = i + 2;
        s32 far = 8 - near;
        s32 lift = scale5(3 * ((rig->position.y - rig->origin.y) * far));
        s32 radius;

        base.x = scale3(rig->position.x * near + rig->origin.x * far) + lift;
        base.y = scale3(rig->position.y * near + rig->origin.y * far);
        base.z = scale3(rig->position.z * near + rig->origin.z * far) + lift;

        radius = scale12(gSineTable[((sprite->randomPhase & 255) + 64) & 255] * amplitude);
        {
            const s16 *circle = gSineTable;
            s16 cosine = circle[(sprite->phase + 64) & 255];
            s16 sine;

            output->position.x = base.x + scale12(cosine * radius);
            output->position.y = base.y;
            sine = circle[sprite->phase & 255];
            output->position.z = base.z + scale12(sine * radius);
        }
        sprite->phase = (sprite->phase + 3) & 255;
        sprite->randomPhase += 5;

        PileDriverRig_AnimateSecondary(sprite);
        AnimData_SelectPaletteBank(sprite->graphics, palette);
    }
}
