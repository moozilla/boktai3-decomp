#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/scene_facing.h"
#include "bosses/vanargand/vanargand_projectiles.h"

struct HresvelgrAngles {
    s32 a[2];
};
static const struct HresvelgrAngles sTargetAngles = {{0x80, 0xC0}};
extern s16 gSineTable[];
u16 Sqrt(u32);
static inline void Polar(struct ContactPosition *out, s32 angle, s32 radius)
{
    out->x = VanargandProjectile_Scale(gSineTable[(angle + 0x40) & 255] * radius);
    out->y = 0;
    out->z = VanargandProjectile_Scale(gSineTable[angle & 255] * radius);
}
static inline void Add(struct ContactPosition *a, struct ContactPosition *b)
{
    a->x = b->x + a->x;
    a->y = a->y + b->y;
    a->z = b->z + a->z;
}
static inline void Subtract(struct ContactPosition *a, struct ContactPosition *b)
{
    a->x = a->x - b->x;
    a->y = a->y - b->y;
    a->z = a->z - b->z;
}
s32 Hresvelgr_RefreshTarget(struct HresvelgrTravelActor *p)
{
    struct HresvelgrAngles angles = sTargetAngles;
    struct ContactPosition v;
    struct HresvelgrTravelActor *obj = p;
    struct ContactPosition *o;
    Polar(&v, (p->side << 6) | 0x80, 0x300);
    o = obj->base.playerPositions[0];
    Add(&v, o);
    p->target = v;
    obj->base.body.direction = angles.a[p->side];
    obj->base.animationFacing4 = SceneFacing_FourWay(obj->base.body.direction);
    obj->base.animationFacing8 = SceneFacing_EightWay(obj->base.body.direction);
    Subtract(&v, &obj->base.body.position);
    p->travelSpeed = Sqrt(v.x * v.x + v.z * v.z) * 0x274 / 0x6400;
    /* The four travel-state calls discard the return register. */
}
