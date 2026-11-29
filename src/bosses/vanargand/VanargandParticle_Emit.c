#include "bosses/vanargand/sprite_particles.h"
#include "engine/ram.h"
#include "player/cutscene/player_cue_sequence.h"

extern const s16 gUnk_086149C4[];
void VanargandParticle_CreateManager(void);
struct VanargandParticle *VanargandParticle_FindFreeSlot(struct VanargandParticlePool *, s32 *);
void VanargandParticle_SetUpdateCallback(struct VanargandParticleParams *,
                                         u32 (*)(struct VanargandParticle *, s32));
u32 VanargandParticle_OnDefaultUpdate(struct VanargandParticle *, s32);
void Memory_Copy(void *, const void *, s32);
s32 Mod(s32, s32);
void Sprite_LinkToList(void *, u32);
u32 Anim_SetSequence(void *, void *, u32, u32, u32);

static inline s32 Truncate(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}

s32 VanargandParticle_Emit(struct VanargandParticleParams *params, struct ContactPosition *position)
{
    struct VanargandParticlePool *pool = (struct VanargandParticlePool *)gSpriteParticleManager;
    struct VanargandParticle *particle;
    s32 slot;
    struct ContactSwarmSprite *sprite;
    struct ContactPosition *heading;
    s32 speed, direction;
    if (!pool) {
        VanargandParticle_CreateManager();
        return -1;
    }
    particle = VanargandParticle_FindFreeSlot(pool, &slot);
    if (!particle)
        return -1;
    VanargandParticle_SetUpdateCallback(params, VanargandParticle_OnDefaultUpdate);
    Memory_Copy(&particle->params, params, sizeof(particle->params));
    particle->timer = 0;
    heading = &particle->heading;
    direction = params->direction;
    speed = params->speed;
    heading->x = Truncate(speed * gUnk_086149C4[(direction + 0x40) & 0xff]);
    heading->y = 0;
    heading->z = Truncate(speed * gUnk_086149C4[direction & 0xff]);
    particle->sprite.position = *position;
    particle->x = position->x << 12;
    particle->y = position->y << 12;
    particle->z = position->z << 12;
    if (Mod(particle->timer, 10) == 0)
        particle->params.velocityX >>= 1;
    if (Mod(particle->timer, 20) == 0)
        particle->params.velocityY >>= 1;
    AnimData_Load(&particle->resource, params->resource);
    sprite = &particle->sprite;
    sprite->frame = params->frame;
    if (params->paletteBank >= 0)
        AnimData_SelectPaletteBank(&particle->resource, params->paletteBank);
    sprite->flags &= ~1;
    Sprite_LinkToList(sprite, 0);
    particle->sprite.priority = 1;
    if (particle->params.script) {
        particle->sequenceResource = ScriptProc_Start(0x922E, particle->params.script);
        Anim_SetSequence(&particle->animation, particle->sequenceResource,
                         particle->params.sequence, 0, 0);
        PlayerCue_StepSequence(sprite, &particle->animation);
    }
    pool->activeMask |= 1 << slot;
    return 0;
}
