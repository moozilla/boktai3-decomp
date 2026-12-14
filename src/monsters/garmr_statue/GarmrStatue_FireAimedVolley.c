#include "engine/math/math_shift.h"
#include "monsters/garmr_statue.h"
#include "engine/math/scene_vec.h"
#include "engine/math/random.h"
#include "engine/engine_globals.h"
extern s16 gSineTable[];
s32 Mod(s32, s32);
struct ContactPosition *Player_GetEffectivePosition(s32);
void Sound_PlaySong(u32);
void GarmrStatue_WaitForPlayerApproach(void);
void SpriteEffectController_Create(void *, void *, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32,
                                   s32, s32, u32, s32, u32, u32);
static inline void CopyPosition(struct ContactPosition *out, struct ContactPosition *in)
{
    *out = *in;
}
static inline void Polar(struct ContactPosition *v, s32 angle, s32 length)
{
    v->x = Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * length, 12);
    v->y = 0;
    v->z = Math_ShiftTowardZero(gSineTable[angle] * length, 12);
}
u32 GarmrStatue_FireAimedVolley(struct GarmrStatue *p)
{
    struct ContactPosition position, velocity;
    struct ContactPosition *pos, *player, *origin;
    u8 angle;
    s32 half, speed, range;
    u32 effectMask = 0x400000;
    u32 effectKind = 0xb6;
    if (Mod(p->fireTimer, 10) == 0 && p->fireTimer > 45) {
        pos = &position;
        origin = &p->sprite.coordinates.position;
        CopyPosition(pos, origin);
        pos->y += 128;
        player = Player_GetEffectivePosition(0);
        angle = Math_Atan2(player->x - origin->x, player->z - origin->z);
        angle = angle + (Random_NextSample() & 31) - 16;
        half = p->projectileSpeed >> 1;
        range = p->projectileSpeed - half;
        speed = half;
        if (range)
            speed += Mod(Random_NextSample(), range);
        Polar(&velocity, angle, speed);
        if (Mod(p->fireTimer, 20) == 0) {
            SpriteEffectController_Create(&position, &velocity, 0x4384, 0xf62b, 0, 0x200, 9,
                                          effectKind, 2, 0, 0, 0, p->effectA, p->effectB,
                                          effectMask, p->effectC, 0, 0);
        } else {
            SpriteEffectController_Create(&position, &velocity, 0x4384, 0xf62b, 0, 0x400, 9,
                                          effectKind, 2, 0, 0, 0, p->effectA, p->effectB,
                                          effectMask, p->effectC, 0, 0);
        }
        Sound_PlaySong(0x51b);
    }
    if (p->fireTimer > 0)
        p->fireTimer--;
    else
        p->update = GarmrStatue_WaitForPlayerApproach;
    return 0;
}
