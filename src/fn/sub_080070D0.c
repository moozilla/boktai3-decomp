// Trigger_UpdateProximity returns s32 in the ROM (r0 stays live; it never sets it). include/item_container.h still
// declares it void: rename that declaration away here until the header is fixed.
#define Trigger_UpdateProximity sub_080070D0_hdr
#include "global.h"
#include "item_container.h"
#undef Trigger_UpdateProximity
// MATCHING_CONCESSION: register-pinning

extern u32 gUnk_02000560[];
extern s32 gUnk_02000478;
extern u16 gUnk_02000534, gUnk_02000500;

void ScaledShadow_Destroy(void *);
s32 sub_0822D490(s32, s32);
u8 *TerrainModifiers_FindCellOverride(s32, s32);
void ScaledShadow_Disable(void *);
void sub_08017044(s32, s32, s32, s32, struct SceneVec *, struct SceneVec *, s32, struct Trigger *);
u8 Sprite_BlinkUntilExpired(void *, u32, s32, s32);
void ParticleSprite_Initialize(struct TriggerSprite *, struct TriggerGraphics *, u32);
void Effect_SetOrigin(struct TriggerSprite *, s32, s32);
s32 Terrain_HasHigherCorner(struct SceneVec *, s32);
s32 Region_FindContaining();
void ScaledShadow_Initialize(void *, struct SceneVec *, s32, s32, s32, s32, s32, s32, s32, s32,
                             s32);

static inline u32 frame_factor(u16 v)
{
    register u32 value asm("r1") = v;
    u32 mask = 15;
    return mask & value;
}
static inline s32 absolute(s32 value)
{
    if (value < 0)
        value = -value;
    return value;
}
static inline u8 nearby(struct SceneVec *p, struct SceneVec *a, struct TriggerOpener *actor)
{
    if (absolute(p->x - actor->position.x) <= 95 && absolute(p->y - a->y) <= 127) {
        s32 distance = absolute(p->z - a->z);
        register u32 yes asm("r0") = 1;
        asm("" : : "r"(yes));
        if (distance <= 95)
            return yes;
    }
    return 0;
}
static inline s32 cellIndex(struct SceneVec *pos)
{
    s32 x = pos->x >> 8, z = pos->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gUnk_030052F8 || (u32)z >= gUnk_030052FC)
        return 0;
    return gUnk_030052F4->rows[z] + x;
}
static inline s32 groundHeight(struct SceneVec *position)
{
    s32 index = cellIndex(position), height;
    u8 *cell = TerrainModifiers_FindCellOverride(index, 1);
    u32 kind;
    if (cell)
        cell += 4;
    else
        cell = gUnk_030052F4->cells + 12 + index * 4;
    kind = *cell >> 4;
    height = (*cell & 15) << 8;
    switch (kind) {
        case 1:
            height -= (u8)position->z;
            break;
        case 2:
            height -= (u8)position->x;
            break;
    }
    return height;
}
static inline s32 stateMode(void)
{
    struct Player *state = gUnk_02000580[0];
    if (state) {
        u32 active = state->active;
        s32 yes = 0;
        if (active && state->sceneMode == 4)
            yes = 1;
        return yes;
    }
    return 0;
}
static inline s32 globalMode(void)
{
    u32 active = gUnk_02000534;
    s32 yes = 0;
    if (active && gUnk_02000500 == 4)
        yes = 1;
    return yes;
}
static inline s32 scale(s32 input)
{
    s32 value = input * 3;
    if (value >= 0)
        value >>= 5;
    else
        value = -((-value) >> 5);
    return value;
}
static inline s32 scaleHeight(s32 input)
{
    s32 value = input * 3;
    if (value >= 0)
        return value >> 5;
    return -((-value) >> 5);
}
static inline u8 sameRegion(struct Trigger *p)
{
    u32 current = ({
        struct GameState *world = gUnk_02000710;
        u32 offset = 0x5A0;
        *(u32 *)((u8 *)world + offset);
    });
    u32 region = p->sound;
    if (current == region)
        return 1;
    return 0;
}

static inline s32 inBox(struct SceneVec *v, struct SceneVec *proj, s16 *o, struct Player *actor,
                        s32 dy)
{
    if (absolute(v->y - actor->position.y) <= 127 && absolute(o[0] - proj->x) <= 14 && dy >= -24) {
        if (dy <= 4)
            return 1;
    }
    return 0;
}
s32 Trigger_UpdateProximity(struct TriggerManager *manager, struct Trigger *p)
{
    s16 box[3];
    struct SceneVec pos;
    s32 armed, i;
    {
        s16 *out = box;
        struct SceneVec *v = p->position;
        s32 x = v->x, z = v->z, a, y;
        out[0] = scale(x - z);
        a = scale(x + z);
        y = scaleHeight(v->y);
        out[1] = a - y;
        out[2] = a + y;
    }
    if (p->cooldown && --p->cooldown == 0) {
        p->shake = 4;
        p->baseX = p->position->x;
        p->baseZ = p->position->z;
    }
    armed = 1;
    for (i = 0; i < 4; i++) {
        struct Player *actor = manager->actors[i];
        struct SceneVec *proj, *v;
        s32 dy, near;
        s16 *o = box;
        if (!actor)
            continue;
        {
            u32 mask = 12;
            if (gUnk_02000560[i] & mask)
                continue;
        }
        v = p->position;
        proj = (struct SceneVec *)(i * 8 + (u32)manager);
        proj = (struct SceneVec *)((u8 *)proj + 60);
        dy = o[1] - proj->y;
        near = inBox(v, proj, o, actor, dy);
        if (!near)
            continue;
        pos = *p->position;
        pos.y += 128;
        if (!(gUnk_030053F4 & 2048) && !sub_0822D490(p->id, p->kind)) {
            if (p->armed && !p->cooldown) {
                if (p->id <= 5) {
                    sub_08017044(p->id, p->kind, 1, i, &pos, &pos, 24, p);
                    Sound_PlaySongChecked(272);
                }
                p->cooldown = 36;
                p->shake = 4;
                p->baseX = p->position->x;
                p->baseZ = p->position->z;
            }
        } else {
            p->actor = i;
            if (p->id <= 5)
                sub_08017044(p->id, p->kind, 0, i, &pos, &pos, 24, p);
            if (!(gUnk_030053F4 & 2048))
                Sound_PlaySongChecked(272);
            {
                s32 event;
                if (gUnk_030053F4 & 2048)
                    event = 1;
                else
                    event = sub_0822D490(p->id, p->kind) == 1;
                Trigger_RunScript(p, *(u16 *)&p->script, event);
            }
            p->flags |= 1;
            break;
        }
        armed = 0;
    }
    p->armed = armed;
}
