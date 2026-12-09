#include "bosses/nidhoggr/nidhoggr_duel_orb.h"

static inline void NidhoggrDuelOrb_EnterState(struct OrbitContactActor *actor, u32 state)
{
    actor->state = state;
    actor->stateFlag = 1;
    actor->stateFrame = 0;
}

void NidhoggrDuelOrb_UpdateInactive(struct OrbitContactActor *actor)
{
    if (actor->stateFlag) {
        actor->sprite.flags |= 1;
        actor->radius = 0;
        actor->angle = 192;
    }
    ++actor->stateFrame;
}

void NidhoggrDuelOrb_UpdateExpanding(struct OrbitContactActor *actor)
{
    if (actor->stateFlag)
        actor->sprite.flags &= ~1;
    actor->angle += 6;
    actor->radius += 7;
    if (Mod(actor->stateFrame, 20) == 8)
        Sound_PlaySongChecked(0x3BC);
    if (actor->stateFrame > 59) {
        NidhoggrDuelOrb_EnterState(actor, 2);
    }
    ++actor->stateFrame;
}

void NidhoggrDuelOrb_UpdateContracting(struct OrbitContactActor *actor)
{
    actor->angle += 6;
    actor->radius -= 7;
    if (actor->radius < 0)
        actor->radius = 0;
    if (Mod(actor->stateFrame, 20) == 8)
        Sound_PlaySongChecked(0x3BC);
    if (actor->stateFrame > 59) {
        NidhoggrDuelOrb_EnterState(actor, 0);
    }
    ++actor->stateFrame;
}

static void (*sNidhoggrDuelOrbStateHandlers[])(struct OrbitContactActor *) = {
    NidhoggrDuelOrb_UpdateInactive,
    NidhoggrDuelOrb_UpdateExpanding,
    NidhoggrDuelOrb_UpdateContracting,
};

static inline s32 scaleOrbit(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}

s32 NidhoggrDuelOrb_Update(struct OrbitContactActor *actor)
{
    struct ContactPosition *destination;
    const struct ContactPosition *center;
    sNidhoggrDuelOrbStateHandlers[actor->state](actor);
    if (actor->state) {
        struct ContactSwarmSprite *sprite = &actor->sprite;
        struct ContactPosition *position = &actor->sprite.position;
        u32 angle = actor->angle;
        s32 radius = actor->radius;
        position->x = scaleOrbit(gSineTable[(angle + 64) & 255] * radius);
        position->y = 0;
        position->z = scaleOrbit(gSineTable[angle] * radius);
        destination = &sprite->position;
        center = &actor->center;
        sprite->position.x += actor->center.x;
        destination->y += center->y;
        destination->z += center->z;
        Collider_SetPosition(&actor->collider, destination, 0);
        Collider_Refresh(&actor->collider);
    }
    return 0;
}

s32 NidhoggrDuelOrb_Destroy(struct OrbitContactActor *actor)
{
    Sprite_Remove(&actor->sprite);
    return 0;
}

void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);

s32 NidhoggrDuelOrb_Initialize(struct OrbitContactActor *actor,
                               const struct ContactPosition *center, u32 resourceValue)
{
    struct ContactSwarmGraphics *graphics;
    struct ContactSwarmSprite *sprite;
    struct ContactPackedVector bounds, offset;
    struct ContactCollider *collider;
    s32 result;
    actor->center = *center;
    graphics = &actor->graphics;
    if (AnimData_Load(graphics, 0x4148)) {
        sprite = &actor->sprite;
        Sprite_Init(sprite, graphics, 1);
        sprite->priority = 2;
        AnimData_SelectPaletteBank(graphics, 0x15F);
        bounds.x = 128;
        bounds.y = 128;
        bounds.z = 128;
        offset.x = 0;
        offset.y = 128;
        offset.z = 0;
        collider = &actor->collider;
        Collider_Init(collider, 0, 0x2001, 0, 16, &bounds, &offset);
        Collider_SetCallback(collider, NULL, actor);
        Collider_SetAttackProperties(collider, resourceValue, 50, 0, 0x60000, 30);
        result = 0;
    } else {
        result = -1;
    }
    return result;
}

s32 NidhoggrDuelOrb_Initialize(struct OrbitContactActor *, const struct ContactPosition *, u32);

s32 NidhoggrDuelOrb_Update(struct OrbitContactActor *);

s32 NidhoggrDuelOrb_Destroy(struct OrbitContactActor *);

struct OrbitContactActor *NidhoggrDuelOrb_Create(const struct ContactPosition *center,
                                                 u32 resourceValue)
{
    struct OrbitContactActor *actor = Task_Create(8, sizeof(*actor));
    if (actor) {
        Task_SetCallbacks(actor, (void (*)(void *))NidhoggrDuelOrb_Update,
                          (void (*)(void *))NidhoggrDuelOrb_Destroy);
        if (NidhoggrDuelOrb_Initialize(actor, center, resourceValue) < 0) {
            Task_Kill(actor);
            return NULL;
        }
    }
    return actor;
}

void NidhoggrDuelOrb_BeginExpansion(struct OrbitContactActor *actor)
{
    NidhoggrDuelOrb_EnterState(actor, 1);
    actor->angle = 192;
    actor->radius = 0;
}
