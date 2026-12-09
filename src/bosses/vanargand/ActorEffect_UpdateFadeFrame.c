#include "bosses/vanargand/vanargand_effect.h"
struct FadeFrames {
    s32 frames[3];
};
extern const struct FadeFrames gActorEffectFadeFrames;
void ActorEffect_UpdateFadeFrame(struct VanargandEffect *effect)
{
    struct VanargandEffectSprite *sprite = &effect->sprite;
    s32 elapsed;
    switch (effect->variant) {
        case 0:
            elapsed = 30 - effect->lifetime;
            if (elapsed <= 14) {
                struct FadeFrames frames = gActorEffectFadeFrames;
                sprite->frame = frames.frames[elapsed / 5];
            }
            break;
        case 1:
        case 2:
        case 3:
            elapsed = 30 - effect->lifetime;
            if (elapsed <= 29)
                sprite->frame = elapsed / 5;
            break;
    }
}
