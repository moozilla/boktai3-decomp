#include "global.h"
#include "engine/math/scene_vec.h"

struct RatatoskPlayerOffsets {
    struct ContactPosition points[4];
};

extern const struct RatatoskPlayerOffsets gRatatoskPlayerOffsets;

struct ContactPosition *Player_GetEffectivePosition(s32);

struct ContactPosition *Ratatosk_GetPosition(void);

static inline void AddPosition(struct ContactPosition *out, const struct ContactPosition *a,
                               const struct ContactPosition *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

void Ratatosk_GetPlayerOffsetFarthestFromSelf(void *unused, struct ContactPosition *out)
{
    s32 selected = -1;
    struct RatatoskPlayerOffsets offsets = gRatatoskPlayerOffsets;
    struct ContactPosition candidate;
    struct ContactPosition result;
    s32 maximum = 0;
    s32 i;
    struct ContactPosition *self;
    for (i = 0; i < 4; i++) {
        s32 dx, dz, distance;
        AddPosition(&candidate, &offsets.points[i], Player_GetEffectivePosition(0));
        self = Ratatosk_GetPosition();
        dx = candidate.x - self->x;
        dz = candidate.z - self->z;
        distance = dx * dx + dz * dz;
        if (distance > maximum) {
            maximum = distance;
            selected = i;
        }
    }
    AddPosition(&result, &offsets.points[selected], Player_GetEffectivePosition(0));
    *out = result;
}

void Ratatosk_GetPlayerOffsetNearestSelf(void *unused, struct ContactPosition *out)
{
    s32 selected = -1;
    struct RatatoskPlayerOffsets offsets = gRatatoskPlayerOffsets;
    struct ContactPosition candidate;
    struct ContactPosition result;
    u32 minimum = -1;
    s32 i;
    struct ContactPosition *self;
    for (i = 0; i < 4; i++) {
        s32 dx, dz;
        u32 distance;
        AddPosition(&candidate, &offsets.points[i], Player_GetEffectivePosition(0));
        self = Ratatosk_GetPosition();
        dx = candidate.x - self->x;
        dz = candidate.z - self->z;
        distance = dx * dx + dz * dz;
        if (distance <= minimum) {
            minimum = distance;
            selected = i;
        }
    }
    AddPosition(&result, &offsets.points[selected], Player_GetEffectivePosition(0));
    *out = result;
}

/* Four candidate offsets from the player (x, z). */
const struct RatatoskPlayerOffsets gRatatoskPlayerOffsets = {{
    {0x100, 0, -0x300}, {0x300, 0, -0x100}, {-0x100, 0, 0x300}, {-0x300, 0, 0x100}}};
