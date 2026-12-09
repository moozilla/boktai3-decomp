#include "effects/projectiles/projectile_task.h"
#include "engine/word_flags.h"
void ProjectileTask_OnDefaultDirectionalAnimation(void *);
void ProjectileTask_OnType7DirectionalAnimation(void *);
void ProjectileTask_OnType8DirectionalAnimation(void *);
void ProjectileTask_OnType4Animation(void *);
void Projectile_UpdateAnimation(void *);
void Projectile_SpawnImpactPair(void *);

static inline void SetFrame(struct ContactSwarmSprite *sprite, u16 frame)
{
    sprite->frame = frame;
}

// confidence=low: resets projectile time, chooses impact animation, and sets the impact flag.
s32 ProjectileTask_BeginImpactAnimation(struct Task4E01Projectile *p)
{
    struct Task4E01Params *config = &p->params;
    config->flags |= 0x1000;
    p->frame = 0;
    config->speed = 0;
    switch (config->type) {
        case 0:
        case 1:
        case 2:
        case 5:
        case 6:
        case 10:
            SetFrame(&p->sprite, 29);
            Projectile_SetUpdateCallback(config, ProjectileTask_OnDefaultDirectionalAnimation);
            p->frame = 0;
            break;
        case 8:
            SetFrame(&p->sprite, 29);
            Projectile_SetUpdateCallback(config, ProjectileTask_OnType8DirectionalAnimation);
            break;
        case 7:
            SetFrame(&p->sprite, 29);
            Projectile_SetUpdateCallback(config, ProjectileTask_OnType7DirectionalAnimation);
            break;
        case 4:
            Projectile_SetUpdateCallback(config, ProjectileTask_OnType4Animation);
            break;
        case 3:
            if (config->flags & 0x10) {
                p->runtime.animation = 1;
                Anim_RestartSequence(&p->runtime.sequence, p->runtime.resource, 1, 0, 0);
                PlayerCue_StepSequence(&p->sprite, &p->runtime.sequence);
            } else {
                p->runtime.animation = 6;
                Anim_RestartSequence(&p->runtime.sequence, p->runtime.resource, 6, 0, 0);
                PlayerCue_StepSequence(&p->sprite, &p->runtime.sequence);
            }
            Projectile_SetUpdateCallback(config, Projectile_UpdateAnimation);
            break;
        case 11:
            if (!(config->flags & 0x2000))
                SetFrame(&p->sprite, 31);
            Projectile_SetUpdateCallback(config, Projectile_SpawnImpactPair);
            break;
        case 9:
        default:
            break;
    }
    WordFlags_Set(1, &p->flags);
    return 0;
}
