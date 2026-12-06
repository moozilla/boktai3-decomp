#include "global.h"
#include "scene/collision/contact_reaction_vector_layout.h"
// local copy of DamageNumberDisplay_ShowDefaultSize (size 32/0/32) in the Vanargand part unit
void DamageNumberDisplay_Show(u32, u32, u32, u32, struct ContactReactionVector *, u32);
static inline void Vec_Set(struct ContactReactionVector *v, s16 x, s16 y, s16 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
void PairedSceneActor_ShowDamageNumber(u32 a, u32 b, u32 c, u32 d, u32 e)
{
    struct ContactReactionVector v;
    Vec_Set(&v, 32, 0, 32);
    DamageNumberDisplay_Show(a, b, c, d, &v, e);
}