#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/engine.h"
#include "engine/math/random.h"
#include "scene/terrain/terrain_sampling.h"

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, struct AnimSprite *,
                            struct AnimSpriteResource *, u32, u32, u32);
void Hresvelgr_SetHeadingVelocity(struct HresvelgrTravelActor *, s32);
void Hresvelgr_SpawnProjectile(void *, u32, u32);

static inline void SetPaletteBank(struct HresvelgrTravelActor *actor, u16 bank)
{
    actor->animation.paletteBank = bank;
}

/* Traverse a boundary and spawn falling projectiles over valid terrain. */
void Hresvelgr_UpdateBoundaryBarrage(struct HresvelgrTravelActor *actor, u32 tick)
{
    struct BossActionState *action = &actor->action;
    const struct ContactPosition *target = actor->base.playerPositions[0];

    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        ActionState_Reset(action);
        ActionState_SetState(action, 0);
    }

    Hresvelgr_SetFlags(actor, 12);
    switch (action->state) {
        case 0:
            actor->base.actionFlags |= 16;
            if (action->frame > 128) {
                if (!actor->side)
                    Hresvelgr_SetTravelVector(&actor->base.body.position, 1024, 512, target->z);
                else
                    Hresvelgr_SetTravelVector(&actor->base.body.position, target->x, 512, 1024);
                ActionState_AdvanceState(action);
            } else
                action->frame++;
            break;

        case 1:
            actor->base.actionFlags |= 0x1010000;
            if (!action->frame) {
                action->frame = 1;
                Hresvelgr_SetHeading(actor, actor->base.playerBearings[0]);
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 2, 1, 0);
                SetPaletteBank(actor, 0xD000);
                actor->animation.palette = actor->flashPalette[0];
                Sound_PlaySong(0x4D0);
            } else {
                u32 direction;
                Hresvelgr_SetHeadingVelocity(actor, 32);
                if (!(tick & 1))
                    Hresvelgr_SetFlags(actor, 16);
                if (!(tick & 7)) {
                    struct ContactPosition pos;
                    s32 sampleX = Random_NextSample();
                    u32 height;

                    ContactPosition_Set(
                        &pos, actor->base.body.position.x + (sampleX >> 3) % 512 - 256, 0x2000,
                        actor->base.body.position.z + (Random_NextSample() >> 3) % 512 - 256);
                    height = Terrain_SampleHeight(&pos) - 256;
                    if (height <= 0x6FF)
                        Hresvelgr_SpawnProjectile(&pos, 0, 1);
                }

                direction = actor->base.animationFacing4 >> 1;
                if (direction == 0 && actor->base.body.position.x > 0x1400)
                    ActionState_AdvanceState(action);
                else if (direction == 1 && actor->base.body.position.z > 0x1400)
                    ActionState_AdvanceState(action);
            }
            break;

        case 2:
            SetPaletteBank(actor, 0x2F0);
            actor->animation.palette = actor->normalPalette[0];
            Hresvelgr_SetFlags(actor, 16);
            actor->base.actionFinished = 1;
            break;
    }
}
