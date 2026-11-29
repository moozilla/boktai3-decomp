#include "global.h"
#include "scene/collision/contact_position.h"
void SpriteParticle_Create(const struct ContactPosition *, s32, s32, s32, s32, u32, s32, s32, u32,
                           u32, u32, u32, u32, u32, u32, u32, u32, u32);
void TrapSpellParticles_CreateBurst(const struct ContactPosition *position, s32 rise, s32 riseRange,
                                    s32 speed, s32 speedRange, u32 riseDelay, s32 angle,
                                    s32 angleRange, u32 durationScale, u32 priority,
                                    u32 paletteIndex, u32 flags, u32 hiddenFrames)
{
    SpriteParticle_Create(position, rise, riseRange, speed, speedRange, riseDelay, angle,
                          angleRange, durationScale, priority, paletteIndex, flags, hiddenFrames,
                          0x4384, 0xF62B, 0, 0, paletteIndex + 0xB6);
}
