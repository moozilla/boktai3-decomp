#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/video/sprite.h"
#include "scene/collision/contact_position.h"


void AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
void *ScriptProc_Start(u32, u32);

static inline s32 ShiftTowardZero(s32 n, u32 shift)
{
    return n >= 0 ? n >> shift : -((-n) >> shift);
}

static inline void ProjectOffset(struct ContactPosition *out, s32 x, s32 y)
{
    out->x = ShiftTowardZero(((x + y) * 32) / 3 + 0x40, 1);
    out->y = 0x40;
    out->z = ShiftTowardZero(((-x + y) * 32) / 3 + 0x40, 1);
}

static inline void SetOffset(struct ContactPosition *out, s32 x, s32 y)
{
    struct ContactPosition input;
    struct ContactPosition *point;
    s32 a, b;
    input.x = x;
    input.y = y;
    point = &input;
    a = point->x;
    b = point->y;
    ProjectOffset(out, a, b);
}

static inline void SetFrame(struct DisplaySequenceSprite *sprite, u16 frame)
{
    sprite->frame = frame;
}

void Vanargand_InitChargeSprite(struct VanargandPairAttack *parent, struct VanargandChargeSprite *child,
                                struct ContactPosition *anchor)
{
    u8 *animation = child->animation;
    AnimData_Load(animation, 0x89CA);
    *(u16 *)(animation + 6) = 0x6F;
    *(u8 **)(animation + 0xC) = (u8 *)parent->palettes;
    Sprite_Init(child, animation, 0);
    SetFrame(&child->sprite, 0x18);
    child->sprite.priority = 2;
    child->resource = ScriptProc_Start(0x922E, 0x572B);
    child->sprite.flags |= 1;
    child->anchor = anchor;
    child->unknown88 = 0;
    child->unknown78 = 0;
    SetOffset(&child->offset, 0, 0);
}
