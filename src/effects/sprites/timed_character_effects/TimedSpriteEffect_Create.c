#include "global.h"
#include "effects/sprites/timed_character_effect.h"
struct TimedSpriteEffect *Task_Create(u32, u32);
void Task_SetCallbacks(struct TimedSpriteEffect *, void (*)(struct TimedSpriteEffect *),
                       void (*)(struct TimedSpriteEffect *));
void PlayerOrbitEffect_UpdateMovingParticle(struct TimedSpriteEffect *);
void TimedSpriteEffect_Destroy(struct TimedSpriteEffect *);
void Task_Kill(struct TimedSpriteEffect *);
s32 PlayerOrbitEffect_InitMovingParticle(struct TimedSpriteEffect *, u8 *, u32, s32, s32, s32, s32,
                                         s32, s32, u32);
struct TimedSpriteEffect *TimedSpriteEffect_Create(u8 *position, u32 angle, s32 speed,
                                                   s32 spriteFrame, s32 palette, s32 damage,
                                                   s32 knockback, s32 element, u32 extra)
{
    struct TimedSpriteEffect *effect = Task_Create(8, sizeof(*effect));
    if (effect) {
        Task_SetCallbacks(effect, PlayerOrbitEffect_UpdateMovingParticle,
                          TimedSpriteEffect_Destroy);
        if (PlayerOrbitEffect_InitMovingParticle(effect, position, angle, speed, spriteFrame,
                                                 palette, damage, knockback, element, extra) < 0) {
            Task_Kill(effect);
            return 0;
        }
    }
    return effect;
}
