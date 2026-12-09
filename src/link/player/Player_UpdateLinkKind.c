#include "global.h"
#include "engine/engine.h"
#include "player/player.h"
#include "player/player_slot_status.h"
#include "scene/areas/area_effect_link.h"
#include "scene/terrain/terrain_cell_probe.h"
#include "scene/terrain/terrain_sampling.h"
/* Per-update handler for the player in link-play kinds one, two and eight (tentative). */
extern u32 gPlayerLinkFullChargeMovementHandlers[];
extern const s16 gSineTable[];
void Player_AccumulateActionCharge(struct Player *, u32);
void Player_PushInputDirectionHistory(struct Player *);
s32 Player_SelectInputMode(struct Player *);
void Player_ProcessCameraDriftInput(struct Player *, s32);
void Player_ApplySecondaryActionFlags(struct Player *);
void Player_SmoothCameraAnchor(struct Player *);
void LinkPlayer_ClampToRecoveryTerrainCell(struct Player *);
void Player_UpdateModifier08Drift(struct Player *);
u32 Player_IsFlaggedWithGlobalModifier08(u32);
void Player_SetSecondaryActionFlags(struct Player *, u32);
s32 Callback_InvokeActor(void *, void *);

static inline s32 Scale(int x)
{
    if (x >= 0)
        return x >> 12;
    return -(-x >> 12);
}
static inline u8 Charge(s32 slot)
{
    if (!gLinkSession || slot < 0)
        return 0;
    return gLinkSession->playerValues[slot];
}
static inline s32 IsScene5(struct Player *p)
{
    if (p->active != 0 && p->sceneMode == 5)
        return 1;
    return 0;
}
void Player_UpdateLinkKind(struct Player *p)
{
    s32 idx;
    Player_SetStatusBits(&p->statusFlags, 0x4000);
    switch (p->kind) {
        case 1: {
            s32 cond;
            if (p->actionMode == 1 && (p->statusFlags & 0x10)) {
                Player_AccumulateActionCharge(p, Charge(p->slot));
            }
            Player_PushInputDirectionHistory(p);
            idx = Player_SelectInputMode(p);
            Player_ProcessCameraDriftInput(p, idx);
            Callback_InvokeActor(p, (void *)gPlayerLinkFullChargeMovementHandlers[idx]);
            if (p->movementVelocityLocked)
                *(struct SceneVec *)&p->velocityX = p->lockedVelocity;
            Player_ApplySecondaryActionFlags(p);
            if (p->cameraOffsetActive != 0)
                Player_SmoothCameraAnchor(p);
            LinkPlayer_ClampToRecoveryTerrainCell(p);
            Player_UpdateModifier08Drift(p);
            if (p != NULL && IsScene5(p))
                break;
            cond = 0;
            if (!Player_IsFlaggedWithGlobalModifier08(p->movementStatus) && p->tetherMode == 1 &&
                (p->movementContactFlags & p->tetherMode))
                cond = (p->facing & p->tetherMode) != 0;
            if (cond) {
                struct ContactPosition pt;
                u32 ang;
                struct TerrainCell *cell;
                u32 flags;
                if (++p->unk4A6 != 5)
                    break;
                pt = *(struct ContactPosition *)&p->position;
                ang = ((p->facing + 5) & 7) << 5;
                pt.x += Scale(gSineTable[(ang + 0x40) & 0xff] * 0x32);
                pt.z += Scale(gSineTable[ang] * 0x32);
                if (Terrain_SampleHeight(&pt) < (u32)(p->position.y + 0xc8))
                    break;
                cell = cellProps(Terrain_GetCellIndex(&pt));
                flags = ((struct TerrainCell *)cell)->flags;
                flags &= 4;
                if (flags)
                    break;
                p->coordinateAxis = p->facing;
                p->actionFourEnabled = flags;
                p->tetherMode = 4;
                p->tetherPhase = flags;
            } else {
                p->unk4A6 = cond;
            }
            break;
        }
        case 8:
            Player_SetSecondaryActionFlags(p, 8);
            if (p->tetherMode == 0x21) {
                idx = p->tetherMode;
            } else {
                u32 special = p->contactSpecial;
                idx = 0x1f;
                if (special != 0)
                    idx = 0x20;
            }
            Callback_InvokeActor(p, (void *)gPlayerLinkFullChargeMovementHandlers[idx]);
            Player_ApplySecondaryActionFlags(p);
            break;
        case 2:
            Player_SetSecondaryActionFlags(p, 8);
            Callback_InvokeActor(p, (void *)p->triggerAnimationCallback);
            Player_ApplySecondaryActionFlags(p);
            break;
    }
}
