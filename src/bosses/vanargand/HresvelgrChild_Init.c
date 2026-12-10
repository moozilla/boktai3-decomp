#include "global.h"
#include "engine/video/sprite.h"
#include "scene/collision/contact_position.h"

struct VanargandChargeSprite {
    struct DisplaySequenceSprite sprite;
    u8 animation[0x64 - 0x2C];
    u8 sequence[0x10];
    void *resource;
    u32 unknown78;
    u32 argument;
    struct ContactPosition offset;
    u32 unknown88;
};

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

void Vanargand_InitChargeSprite(u8 *parent, struct VanargandChargeSprite *child, u32 argument)
{
    u8 *animation = child->animation;
    AnimData_Load(animation, 0x89CA);
    *(u16 *)(animation + 6) = 0x6F;
    *(u8 **)(animation + 0xC) = parent + 0x718;
    Sprite_Init(child, animation, 0);
    SetFrame(&child->sprite, 0x18);
    child->sprite.priority = 2;
    child->resource = ScriptProc_Start(0x922E, 0x572B);
    child->sprite.flags |= 1;
    child->argument = argument;
    child->unknown88 = 0;
    child->unknown78 = 0;
    SetOffset(&child->offset, 0, 0);
}
