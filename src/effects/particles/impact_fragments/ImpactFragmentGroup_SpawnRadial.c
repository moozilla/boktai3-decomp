#include "effects/particles/fragment_group.h"
#include "engine/math/scene_vec_polar.h"
// confidence=low: allocates a fragment group with randomized direction and lifetime.
static u16 sImpactFragmentFramesByType[] = {3, 0, 0, 0, 0, 0, 0, 0, 0};

static u16 sImpactFragmentResourcesByType[] = {0x84EE, 0xA874, 0xA894, 0xC42D, 0xDF0E,
                                               0xA875, 0xA895, 0x334,  0x1E15};
s32 Mod(s32, s32);
static inline s32 Random(const u16 *table, u32 *rng)
{
    u32 r = (*rng + 1) & 0x3ff;
    *rng = r;
    return table[r];
}
static inline s32 RandomByte(const u16 *table, u32 *rng)
{
    u32 r = (*rng + 1) & 0x3ff;
    *rng = r;
    return *(u8 *)&table[r];
}
s32 ImpactFragmentGroup_SpawnRadial(s32 count, s32 type, const struct ContactPosition *position,
                                    s32 radius, s32 lifetime, s32 lifetimeRange, s32 speed,
                                    s32 speedRange, s32 angle, s32 angleRange, s32 vertical,
                                    s32 verticalRange)
{
    struct FragmentManager *manager;
    struct FragmentGroup *group;
    struct FragmentGroup *current;
    u16 *firstSpeeds;
    u32 *seed;
    s32 i;
    struct SpriteRenderResource *animation;
    u8 *cursor;
    u8 *firstLifetimes;
    s32 j;
    struct SpriteRenderResource *animData;
    if ((!gFragmentManager) && (!ImpactFragmentManager_Create(0, 0)))
        return -1;
    manager = gFragmentManager;
    if (count > 6)
        count = 6;
    j = 0;
    seed = &gRandomIndex;
    group = manager->groups;
    firstSpeeds = manager->groups[0].speed;
    firstLifetimes = manager->groups[0].lifetime;
    animData = &manager->groups[0].animation;
    current = group;
    for (; j < 4; group++,
                  firstSpeeds = (void *)(((u8 *)firstSpeeds) + sizeof(struct FragmentGroup)),
                  firstLifetimes += sizeof(struct FragmentGroup),
                  animData = (void *)((u8 *)animData + sizeof(struct FragmentGroup)), current++,
                  j++) {
        if (!group->active) {
            s32 loaded;
            group->type = type;
            group->count = count;
            loaded = AnimData_Load(animData, sImpactFragmentResourcesByType[group->type]);
            animation = animData;
            if (!loaded)
                return -1;
            if ((group->type == 4) || (group->type == 8))
                AnimData_SelectPaletteBank(animation, group->animation.paletteKey + 1);
            i = 0;
            if (i < count) {
                const u16 *table;
                struct ContactPosition *velocity;
                u16 *speedSlot;
                u8 *lifetimeSlot;
                table = (const u16 *)(0x0203B400 + (group->type >> 8));
                cursor = (u8 *)current;
                velocity = current->velocity;
                speedSlot = firstSpeeds;
                lifetimeSlot = firstLifetimes;
                do {
                    struct DisplaySequenceSprite *sprite;
                    s32 direction;
                    sprite = &current->sprites[i];
                    ((struct FragmentGroup *)((u32)current + (current->active >> 8)))
                        ->initialized[i] = 1;
                    if (!lifetimeRange) {
                        *lifetimeSlot = lifetime;
                    } else {
                        *lifetimeSlot = lifetime + Mod(Random(table, seed), lifetimeRange);
                    }
                    {
                        if (!speedRange) {
                            *speedSlot = speed;
                        } else {
                            *speedSlot = speed + Mod(Random(table, seed), speedRange);
                        }
                    }
                    if (!angleRange)
                        direction = angle;
                    else {
                        direction = angle + Mod(Random(table, seed), angleRange);
                    }
                    velocity->x = gSineTable[(direction + 64) & 255];
                    velocity->z = gSineTable[direction & 255];
                    if (!verticalRange)
                        velocity->y = vertical;
                    else {
                        ((struct FragmentGroup *)cursor)->velocity[0].y =
                            vertical + Mod(Random(table, seed), verticalRange);
                    }
                    sprite->flags &= ~1;
                    sprite->position = *position;
                    sprite->position.x += SceneVec_TruncateComponent(velocity->x * radius);
                    sprite->position.z += SceneVec_TruncateComponent(velocity->z * radius);
                    Sprite_Init(sprite, animation, 0x200);
                    sprite->frame = sImpactFragmentFramesByType[group->type];
                    if (RandomByte(table, seed) <= 128)
                        sprite->flags |= 4;
                    else
                        sprite->flags &= ~4;
                    ((struct FragmentGroup *)((u32)current + (current->active >> 8)))->enabled[i] =
                        1;
                    cursor += 8;
                    velocity++;
                    speedSlot++;
                    lifetimeSlot++;
                    i++;
                } while (i < count);
            }
            group->active = 1;
            break;
        }
    }

    return 0;
}
