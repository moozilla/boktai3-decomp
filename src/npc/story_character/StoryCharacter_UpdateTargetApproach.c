#include "global.h"
#include "scene/motion/scene_facing.h"
#include "engine/engine_globals.h"

struct Vec {
    s16 x, y, z, pad;
};
struct Actor {
    u8 pad0;
    u8 kind;
    u8 pad2[5];
    u8 done;
    u8 pad8[1];
    u8 entered;
    u8 pada[4];
    u16 flags;
    u8 pad10[8];
    u8 phase;
    u8 facing4;
    u8 facing8;
    u8 targetAngle;
    u8 pad1c[56];
    struct Vec target;
    u8 body[9];
    u8 angle;
    u8 pad66[2];
    struct Vec pos;
    struct Vec velocity;
    u8 pad78[92];
    u32 drawable;
    u8 padd8[80];
    struct Vec *sourcePos;
    u8 pad12c[52];
    struct Vec *drawPos;
    u8 pad164[164];
    int speed;
    u32 speedSquared;
    u8 pad210[212];
    int (*callback)(struct Actor *);
};
u8 *TerrainModifiers_FindCellOverride(int, int);
extern const s16 gUnk_086149C4[];
int Actor_PlayAnimationEntry(struct Actor *, int, int, int, int);
void Actor_PlayFootstepSound(struct Actor *, int);
void DisplayAnimation_SetFlags(void *, int);
void DisplayAnimation_ClearFlags(void *, int);
void DisplayAnimation_SetPalette(void *, int, int, int);
void Sound_PlaySong(int);
int Math_Atan2(int, int);
static inline int scale(int v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
static inline u32 walkAnimation(struct Actor *p)
{
    u32 r;
    switch (p->kind) {
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            r = 0;
            break;
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 28:
        case 29:
            r = 0;
            break;
        case 27:
            r = 9;
            break;
        default:
            r = 0;
            break;
    }
    return r;
}
// confidence=low: turns toward a target and stops inside its squared-distance threshold;
// Actor_UpdateRunToPosition without the callback test, choosing animation 9 for kind 27.
void StoryCharacter_UpdateTargetApproach(void *unused, struct Actor *p)
{
    struct Vec *pos;
    struct Vec *target;
    int dx;
    int dz;
    u32 distance;
    u32 limit;
    struct Vec *from;
    struct Vec *to;
    int value;
    u8 *out;
    if (p->entered) {
        p->entered = 0;
        p->done = 0;
        Actor_PlayAnimationEntry(p, walkAnimation(p), 1, 0, 4);
        p->phase = 0;
    }
    pos = &p->pos;
    target = &p->target;
    dx = target->x - pos->x;
    dz = target->z - pos->z;
    distance = dx * dx + dz * dz;
    limit = p->speedSquared;
    from = pos;
    to = target;

    if (distance <= limit) {
        p->pos = p->target;
        p->done = 1;
    } else {
        u8 *ap = &p->angle;
        struct Vec *vel = &p->velocity;
        int angle = *ap;
        int speed = p->speed;

        s32 product = speed * gUnk_086149C4[(angle + 64) & 255];
        u8 *savedAngle = ap;

        vel->x = scale(product);
        vel->y = 0;
        vel->z = scale(speed * gUnk_086149C4[angle]);
        p->targetAngle = Math_Atan2(to->x - from->x, to->z - from->z);
        value = p->targetAngle;
        out = savedAngle;

        *out = value;
        p->facing8 = SceneFacing_EightWay(value);
        p->facing4 = SceneFacing_FourWay(value);
        Actor_PlayAnimationEntry(p, walkAnimation(p), 1, 0, 1);
    }
    Actor_PlayFootstepSound(p, 3);
}
