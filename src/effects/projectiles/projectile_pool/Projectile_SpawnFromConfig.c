#include "effects/projectiles/projectile_pool.h"
#include "player/cutscene/player_cue_sequence.h"
#include "engine/ram.h"
#include "engine/engine.h"
#include "engine/math/scene_vec_polar.h"
#include "objects/scene_object.h"
struct TimedProjectilePool *ProjectilePool_Create(void);
void Collider_SetAttackProperties(void *, s32, s32, u32, u32, s32);
s32 Sprite_LinkToList(void *, u32);
struct SceneBody *SceneBody_GetById(u32);
s32 Projectile_SpawnFromConfig(struct ProjectileConfig *params, struct ContactPosition *pos)
{
    struct TimedProjectilePool *pool = gProjectilePool;
    struct ProjectileSlot *slot;
    s32 index;
    struct ContactCollider *collider;
    struct DisplaySequenceSprite *o;
    if (!pool) {
        pool = ProjectilePool_Create();
        if (!pool)
            return -1;
    }
    slot = ProjectilePool_FindFreeSlot(pool, &index);
    if (!slot)
        return -1;
    Memory_Copy(&slot->params, params, sizeof(*params));
    slot->timer = 0;
    SceneVec_SetPolarXZ(&slot->velocity, params->angle, params->speed);
    collider = &slot->collider;
    Collider_SetAttackProperties(collider, params->power, params->knockback, params->rewardFlags,
                                 params->attackFlags, params->immunity);
    collider->bounds = params->bounds;
    collider->offset = params->offset;
    Collider_SetPosition(collider, pos, 0);
    slot->sprite.position = *pos;
    AnimData_Load(slot->graphics, params->graphicsId);
    {
        struct DisplaySequenceSprite *t = &slot->sprite;
        s32 bank;
        t->frame = params->frame;
        bank = params->palette;
        o = t;
        if (bank >= 0)
            AnimData_SelectPaletteBank(slot->graphics, bank);
    }
    o->flags &= ~1;
    Sprite_LinkToList(o, 0);
    if (slot->params.script) {
        slot->scriptProc = ScriptProc_Start(0x922E, (u16)slot->params.script);
        if (slot->params.variants == 0) {
            Anim_SetSequence(&slot->anim, slot->scriptProc, (u16)slot->params.sequence, 0, 0);
        } else if (slot->params.variants == 4) {
            u32 var = (((u16)slot->params.angle + 0x60) >> 6) & 3;
            Anim_SetSequence(&slot->anim, slot->scriptProc, (u16)slot->params.sequence, var, 0);
        } else {
            u32 var = (((u16)slot->params.angle + 0x70) >> 5) & 7;
            Anim_SetSequence(&slot->anim, slot->scriptProc, (u16)slot->params.sequence, var, 0);
        }
        {
            struct ContactSwarmSprite *sprite = (struct ContactSwarmSprite *)o;
            PlayerCue_StepSequence(sprite, &slot->anim);
        }
    }
    if (params->homingFrames) {
        struct SceneBody *body = SceneBody_GetById(params->bodyId);
        if (body)
            slot->target = (struct ContactPosition *)&body->position;
    }
    slot->params.baseY = slot->sprite.position.y;
    if (params->spriteFlag)
        o->flags |= 0x200;
    pool->mask |= 1 << index;
    return 0;
}
