#include "monsters/sword/sword_task.h"

void Sound_PlaySong(u32);
void SparkParticle_Spawn(void *, s32, void *, s32, s32, s32, s32, s32);
u8 Sprite_BlinkUntilExpired(void *, u32, s32, s32);

static inline u8 Take(struct SwordComponent *s)
{
    u32 test = 1;
    u8 *p = &s->entryFlags;
    u8 value = *p;
    test &= value;
    if (test) {
        u32 zero;
        s32 mask = -2;
        mask &= value;
        zero = 0;
        *p = mask;
        s->entryReset = zero;
        return 1;
    }
    return 0;
}
static inline void TargetMotion_SetFlag(struct SwordComponent *component, u8 flag)
{
    component->entryFlags |= flag;
}
void TargetMotion_UpdateFlashingExit(struct SwordComponent *component)
{
    struct SwordTask *parent = component->parent;
    struct ContactPosition position, size;
    if (Take(component)) {
        component->attack.flags |= 4;
        component->body.flags |= 4;
        component->blinkElapsed = 0;
        component->blinkDuration = 20;
    }
    if (Sprite_BlinkUntilExpired(component, component->blinkElapsed, 10, 30)) {
        AnimData_SelectPaletteBank((void *)component->sprite.resource, parent->paletteBank);
        {
            u8 state = 5;
            component->active = 0;
            component->phase = state;
        }
        TargetMotion_SetFlag(component, 1);
    } else {
        if (!(component->blinkElapsed & 7)) {
            position = *(struct ContactPosition *)&component->attack.x;
            position.x += 100;
            position.y += 100;
            position.z += 100;
            size.x = 80;
            size.y = 60;
            size.z = 40;
            SparkParticle_Spawn(&position, 1, &size, 0, 0, 14, 2, 2);
            Sound_PlaySong(366);
        }
        component->blinkElapsed += 2;
    }
}
