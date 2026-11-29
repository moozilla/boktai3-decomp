#include "global.h"
#include "scene/collision/contact_position.h"
void SpriteParticle_Create(const struct ContactPosition *, s32, s32, s32, s32, u32, s32, s32, u32,
                           u32, u32, u32, u32, u32, u32, u32, u32, u32);
void SpriteParticle_ForwardCreate(const struct ContactPosition *position, s32 rise, s32 riseRange,
                                  s32 speed, s32 speedRange, u32 riseDelay, s32 angle,
                                  s32 angleRange, u32 durationScale, u32 priority, u32 paletteIndex,
                                  u32 flags, u32 hiddenFrames, u32 graphicsId,
                                  u32 sequenceResourceId, u32 sequenceId, u32 row, u32 paletteBank)
{
    SpriteParticle_Create(position, rise, riseRange, speed, speedRange, riseDelay, angle,
                          angleRange, durationScale, priority, paletteIndex, flags, hiddenFrames,
                          graphicsId, sequenceResourceId, sequenceId, row, paletteBank);
}
