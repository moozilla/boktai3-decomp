#ifndef GUARD_RESOURCE_STATION_H
#define GUARD_RESOURCE_STATION_H
#include "system/game_state/game_state.h"
#include "engine/ram.h"
#include "engine/task.h"
/* Tentative identity: a station that transfers stored resource into player+428. */
struct ResourceStationPosition {
    s16 x, y, z, pad;
} __attribute__((aligned(4)));
struct ResourceStationSprite {
    u32 flags;
    u8 unknown4[0xC];
    u16 frame;
    u8 unknown12[0xA];
    struct ResourceStationPosition position;
    u8 unknown24[8];
};
struct ResourceStationDigit {
    u8 unknown0[8];
    u32 flags;
    u8 unknownC[0x14];
    struct ResourceStationPosition position;
    u8 unknown28[0x38];
};
struct ResourceStationPlayer {
    u8 unknown0[0x1C];
    u32 stateTag, flags; /* stateTag interpretation is tentative; active value is1 */
    u8 unknown24[12];
    struct ResourceStationPosition position;
    u8 unknown38[0x310];
    const u16 *inputKeys; /* 0x348, same input view as Player.inputKeys. */
    u8 unknown34C[0xCC];
    u8 actionMode;
    u8 unknown419[0xF];
    u16 resource, resourceMaximum;
    u8 unknown42C[0x2B];
    u8 action, actionPhase;
    u8 unknown459[0xB];
    u8 busy;
    u8 unknown465[0x87];
    const u16 *input;
};
struct ResourceStation {
    u8 task[0x18];
    struct ResourceStationSprite sprite;
    u8 graphics[0x1C];
    u8 digitGraphics[0x20];
    struct ResourceStationDigit digits[4];
    u8 collider[0x54];
    struct ResourceStationPosition triggerPosition;
    struct ResourceStationPlayer *player;
    u16 scriptHandle;
    u8 state, animationFrame, nearby, digitsVisible;
    u16 interactionVariant;
};
void AnimData_SelectPaletteBank(void *, s32);
void ResourceStation_InitializeSprite(struct ResourceStation *);
void ResourceStation_SetTriggerPosition(struct ResourceStation *);
s32 ResourceStation_InitializeCollider(struct ResourceStation *);
void ResourceStation_InitializeDigits(struct ResourceStation *);
s32 ResourceStation_Initialize(struct ResourceStation *, u32, u32);
void ResourceStation_ReadDisplayCommands(struct ResourceStation *);
void ResourceStation_CheckInteraction(struct ResourceStation *);
void ResourceStation_TransferStoredResource(struct ResourceStation *);
void ResourceStation_UpdateAnimation(struct ResourceStation *);
void ResourceStation_UpdateDigits(struct ResourceStation *);
u32 ResourceStation_Tick(struct ResourceStation *);
u32 ResourceStation_Destroy(struct ResourceStation *);
#endif
