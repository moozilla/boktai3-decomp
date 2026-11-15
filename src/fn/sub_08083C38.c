// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "scene_actor_control_helpers.h"
#include "engine.h"
// confidence=low: advances a curved position and its randomized phase timer.
static inline s32 Shift10(s32 value)
{
    return value >= 0 ? value >> 10 : -((-value) >> 10);
}
static inline void Subtract(struct ContactPosition *out, struct ContactPosition *a,
                            struct ContactPosition *b)
{
    out->x = b->x - a->x;
    out->y = b->y - a->y;
    out->z = b->z - a->z;
}
static inline void Interpolate(struct ContactPosition *out, struct ContactPosition *start,
                               struct ContactPosition *end, s32 initialScale, s32 t, s32 finalScale,
                               s32 speed)
{
    struct ContactPosition delta, tangent;
    s32 square, cube, twiceCube, thriceSquare, sway, final;
    s32 scaled, value;
    Subtract(&delta, start, end);
    ZeroFill8(&tangent);
    square = Shift10(t * t);
    cube = Shift10(square * t);
    twiceCube = cube * 2;
    thriceSquare = square * 3;
    sway = (cube - 2 * square + t) * speed;
    final = (cube - square) * finalScale;
    scaled = ((twiceCube - thriceSquare + 1) * tangent.x) * initialScale;
    value = (thriceSquare - twiceCube) * delta.x;
    value = scaled + value + sway + final;
    out->x = start->x + Shift10(value);
    scaled = ((twiceCube - thriceSquare + 1) * tangent.y) * initialScale;
    value = (-twiceCube + thriceSquare) * delta.y;
    value = scaled + value + sway + final;
    out->y = start->y + Shift10(value);
    scaled = ((twiceCube - thriceSquare + 1) * tangent.z) * initialScale;
    value = (-twiceCube + thriceSquare) * delta.z;
    value = scaled + value + sway + final;
    out->z = start->z + Shift10(value);
}
s32 sub_08083C38(struct SceneActorRegistryResetView *actor)
{
    struct SceneActorControlMotionState *state =
        (struct SceneActorControlMotionState *)actor->context;
    struct ContactPosition start, end;
    s32 next;
    u32 step;
    u32 elapsed;
    start = state->vectors[0];
    end = state->vectors[1];
    {
        u32 mask = 0xFFFF;
        *(u32 *)&start &= mask;
        *(u32 *)&end &= mask;
    }
    Interpolate(&((struct SceneActorControlPositionView *)state)->position, &start, &end, 1,
                state->field3E0, 0, state->sway);
    elapsed = state->field3E0;
    if (elapsed > 0x3FF) {
        state->field3E0 = 0;
        return 1;
    }
    step = (gRandomIndex + 1) & 0x3FF;
    gRandomIndex = step;
    step = *((const u8 *)RANDOM_TABLE_ADDR + step * 2);
    asm("" : "+r"(step));
    {
        register u16 minimum asm("r1") = 0x100;
        step += minimum;
    }
    next = elapsed + step;
    state->field3E0 = next;
    if ((u16)next > 0x400)
        state->field3E0 = 0x400;
    return 0;
}
