#include "monsters/sword/sword_task.h"

void Sound_PlaySong(u32);
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
u8 Sprite_BlinkUntilExpired(void *, u32, s32, s32);

void TargetMotion_UpdateFlashingExit(struct SwordComponent *component)
{
    struct SwordTask *parent = component->motion.parent;
    struct ContactPosition position, size;
    u8 state;
    if (SwordComponent_TakeEntry(component)) {
        component->attack.flags |= 4;
        component->body.flags |= 4;
        component->motion.blinkElapsed = 0;
        component->motion.blinkDuration = 20;
    }
    if (Sprite_BlinkUntilExpired(component, component->motion.blinkElapsed, 10, 30)) {
        AnimData_SelectPaletteBank((void *)component->sprite.resource, parent->paletteBank);
        state = 5;
        component->motion.active = 0;
        component->motion.phase = state;
        Sword_SetEntryFlags(&component->motion.entryFlags, SWORD_ENTRY_PENDING);
    } else {
        if (!(component->motion.blinkElapsed & 7)) {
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
        component->motion.blinkElapsed += 2;
    }
}
