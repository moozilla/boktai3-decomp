#include "engine/math/random.h"
#include "bosses/sabata/sabata_position_effects.h"
#include "player/player.h"

void Sabata_InitChargeParticles(struct Sabata *actor)
{
    struct ConvergingEffectState *group = &actor->convergingParticles;
    s32 index;
    group->graphics = AnimData_FindEntry(0x1C1E);
    for (index = 0; index < 4; index++) {
        struct ConvergingParticle *particle = &group->particles[index];
        ParticleSprite_Initialize(particle, group->graphics, 1);
        Effect_SetOrigin(particle, -4, -4);
        Effect_SetPalette(particle, 1);
        particle->renderMode = 2;
    }
    group->next = 0;
    group->ticks = 0;
}

void Sabata_RemoveChargeParticles(struct Sabata *actor)
{
    s32 index;
    for (index = 0; index < 4; index++)
        Effect_Remove(&actor->convergingParticles.particles[index]);
}

static inline s32 magnitude(s32 v)
{
    if (v < 0)
        return -v;
    return v;
}

static inline s32 scale(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}

void Sabata_UpdateChargeParticles(struct Sabata *actor)
{
    s32 count, index;
    if (!actor->convergingParticles.active)
        return;
    count = 0;
    for (index = 0; index < 4; index++) {
        struct ConvergingParticle *particle = &actor->convergingParticles.particles[index];
        if (particle->active) {
            struct ConvergingParticle *draw = particle;
            if (magnitude(particle->offsetX) <= 15 && magnitude(particle->offsetZ) <= 15) {
                particle->flags |= 1;
                particle->active = 0;
            } else {
                s32 angle = Math_Atan2(particle->offsetX, particle->offsetZ);
                particle->offsetX -= scale(particle->speed * gSineTable[(angle + 64) & 255]);
                particle->offsetZ -= scale(particle->speed * gSineTable[angle & 255]);
                draw->position.x = actor->chargePoint.x + particle->offsetX;
                draw->position.z = actor->chargePoint.z + particle->offsetZ;
                if (++particle->ticks == 4)
                    SpriteDrawable_SelectTileFrame(draw, actor->convergingParticles.graphics,
                                                   particle->kind + 1);
                count++;
            }
        }
    }
    if (!count)
        actor->convergingParticles.active = 0;
}

static inline s32 random_value(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(u16 *)((u8 *)gRandomTable + (gRandomIndex << 1));
}

void Sabata_SpawnChargeParticle(struct Sabata *actor,
                                         struct SceneVec *pos)
{
    if ((++actor->convergingParticles.ticks & 3) == 0) {
        struct ConvergingParticle *particle =
            &actor->convergingParticles.particles[actor->convergingParticles.next];
        struct ConvergingParticle *draw = particle;
        s32 angle;
        s32 radius;
        particle->flags &= ~1;
        particle->kind = 4;
        SpriteDrawable_SelectTileFrame(particle, actor->convergingParticles.graphics, 4);
        angle = ParticleRandom_ReadDirectSample(gRandomTable) & 255;
        radius = (u16)ParticleRandom_ReadDirectSample(gRandomTable) % 128 + 256;
        particle->offsetX = scale(radius * gSineTable[(angle + 64) & 255]);
        particle->offsetZ = scale(radius * gSineTable[angle]);
        draw->position = *pos;
        draw->position.x += particle->offsetX;
        draw->position.z += particle->offsetZ;
        particle->speed = (random_value() & 7) + 28;
        particle->ticks = 0;
        particle->active = 1;
        actor->convergingParticles.active = 1;
        if ((++actor->convergingParticles.next) > 3) {
            actor->convergingParticles.next = 0;
        }
    }
}

void Sabata_SetChargePoint(struct Sabata *actor)
{
    actor->chargePoint = actor->base.body.position;
    actor->chargePoint.x -= 20;
    actor->chargePoint.y += 330;
    actor->chargePoint.z += 60;
}

void Sabata_EmitSparks(struct Sabata *actor)
{
    struct AnimSprite *graphics = &actor->graphics;
    struct ContactPackedVector size;
    int index;
    for (index = 0; index < 2; index++) {
        int angle, speed;
        int count;
        size.x = 164;
        size.y = 16;
        size.z = 164;
        angle = (u8)Random_NextSample();
        count = (Random_NextSample() & 3) + 2;
        speed = (Random_NextSample() & 3) + 20;
        SparkParticle_Spawn(&graphics->position, 3, &size, angle, count, speed, 2, 2);
    }
}

int Sabata_OnDamage(struct Sabata *actor, int kind, int damage)
{
    struct SceneActorBody *body = &actor->base.body;
    u32 mask;
    switch (kind) {
        case 0:
            actor->base.health += damage;
            actor->lastDamage = damage;
            Sabata_EndStep(actor, SABATA_OUTCOME_HURT);
            Sabata_StartStep(actor, SABATA_MODE_REACTION, 0, SABATA_REACTION_FLINCH);
            Sabata_EnterMove(actor, SabataMove_Flinch, SABATA_MOVE_FLINCH);
            Sabata_RequestMove(actor, SABATA_MOVE_FLINCH);
            break;
        case 2:
            Sabata_StartStep(actor, SABATA_MODE_REACTION, 0, SABATA_REACTION_KNOCKBACK);
            Sabata_RequestMove(actor, SABATA_MOVE_KNOCKBACK);
            actor->hitDirection = body->direction + 0x80;
            break;
        case 1:
            actor->hitDirection = actor->base.players[0]->unk2D;
            mask = 2;
            actor->base.actionFlags |= mask;
            Sabata_StartStep(actor, SABATA_MODE_REACTION, 0, SABATA_REACTION_DEFEAT);
            Sabata_RequestMove(actor, SABATA_MOVE_DEFEAT);
            break;
    }
    return 1;
}

s32 Sabata_RouteTo(struct Sabata *actor, struct ContactPosition *destination)
{
    if (Nav_IsPositionInMesh(&actor->route, &actor->base.body.position, destination) &&
        NavMesh_FindRoute(&actor->route, &actor->base.body.position, destination))
        return 1;
    return 0;
}
