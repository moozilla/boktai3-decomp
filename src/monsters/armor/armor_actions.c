#include "global.h"
#include "monsters/armor/armor_action.h"
#include "monsters/armor/scene_combat_actor.h"
#include "player/player.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "scene/collision/packed_contact_vector.h"
#include "script/script_call_arguments_layout.h"
#include "system/game_state/game_state.h"

extern struct GameState *gGameState;

struct ArmorFacingAction6Actor {
    u8 f0[0x48];
    s16 a48;
    s16 a4a;
    s16 a4c;
    u8 g0[0xB39 - 0x4E];
    u8 b39;
    u8 b3a;
    u8 f1;
    u8 b3c;
    u8 b3d;
    u8 b3e;
    u8 b3f;
    u8 b40;
    u8 b41;
    u8 b42;
    u8 b43;
    u8 f2;
    u8 b45;
    u8 g1[0x1124 - 0xB46];
    s16 x;
    s16 y;
    s16 z;
};

s32 Math_Atan2(s32, s32);

void Armor_UpdateFacingAction6(struct SceneCombatActor *p)
{
    switch (p->behaviorPhase) {
        case 0: {
            s32 angle = Math_Atan2(gGameState->positionX - p->navigation.referencePosition.x,
                                   gGameState->positionZ - p->navigation.referencePosition.z);
            angle = (angle + 0x20) & 0xc0;
            if (p->heading != angle)
                ActorController_StartTurn(p, angle);
            else if (Armor_TryStartAction(p, 6))
                p->behaviorPhase = 1;
            break;
        }
        case 1:
            if (p->actionPhase == 0xff)
                p->behaviorPhase = 0xff;
            break;
    }
}

struct P {
    u32 x : 16, y : 16, z : 16, w : 16;
};

void Armor_UpdateFacingAction9(struct ArmorFacingAction6Actor *p)
{
    switch (p->b3d) {
        case 0: {
            struct P v;
            s32 angle;
            v.x = gGameState->positionX;
            v.y = gGameState->positionY;
            v.z = gGameState->positionZ;
            angle = Math_Atan2((s16)v.x - p->a48, (s16)v.z - p->a4c);
            angle = (angle + 0x20) & 0xc0;
            if (p->b39 != angle)
                ActorController_StartTurn(p, angle);
            else if (Armor_TryStartAction(p, 9))
                p->b3d = 1;
            break;
        }
        case 1:
            if (p->b40 == 0xff)
                p->b3d = 0xff;
            break;
    }
}

void Armor_UpdateFacingAction29(struct ArmorFacingAction6Actor *p)
{
    switch (p->b3d) {
        case 0: {
            struct P v;
            s32 angle;
            v.x = gGameState->positionX;
            v.y = gGameState->positionY;
            v.z = gGameState->positionZ;
            angle = Math_Atan2((s16)v.x - p->a48, (s16)v.z - p->a4c);
            angle = (angle + 0x20) & 0xc0;
            if (p->b39 != angle)
                ActorController_StartTurn(p, angle);
            else if (Armor_TryStartAction(p, 29))
                p->b3d = 1;
            break;
        }
        case 1:
            if (p->b40 == 0xff)
                p->b3d = 0xff;
            break;
    }
}

struct E {
    u8 f0[0xB3D];
    u8 a;
    u8 f1[7];
    u8 b;
};

void Armor_StartAction7(struct ArmorActionController *p)
{
    if (p->phase == 0) {
        if (Armor_TryStartAction(p, 7) != 0)
            p->phase = 0xff;
    }
}

void Armor_UpdateAction8(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            if (Armor_TryStartAction(p, 8) != 0)
                p->phase = 1;
            break;
        case 1:
            if (p->actionState == 0xff)
                p->phase = 0xff;
            break;
    }
}

struct ArmorProjectileActor {
    u8 pad0[0xd4];
    struct ContactPosition position;
    u8 padDC[0xb26 - 0xdc];
    s16 projectileParam;
    u8 padB28[0xb39 - 0xb28];
    u8 direction;
};

static const struct ContactPosition sArmorPairedProjectileOffsets[] = {
    {89, 128, -89}, {89, 128, 89}, {-89, 128, 89}, {-89, 128, -89}, {89, 128, -89}};

void ActorEffect_Spawn(struct ContactPosition *, struct ContactPosition *, s32, s32, s32, s32, s32,
                       s32, s32, s32);

static inline void Armor_OffsetProjectilePosition(struct ContactPosition *out,
                                                  const struct ContactPosition *base,
                                                  const struct ContactPosition *offset)
{
    out->x = base->x + offset->x;
    out->y = base->y + offset->y;
    out->z = base->z + offset->z;
}

void Armor_SpawnPairedProjectiles(struct ArmorProjectileActor *p)
{
    struct Player *player = gPlayers[0];
    s32 direction = p->direction >> 6;
    s32 i;
    struct ContactPosition position;
    for (i = 0; i < 2; i++) {
        const struct ContactPosition *offset = &sArmorPairedProjectileOffsets[direction + i];
        Armor_OffsetProjectilePosition(&position, &p->position, offset);
        ActorEffect_Spawn(&position, (struct ContactPosition *)&player->position,
                          p->projectileParam, 20, 0x40000, 30, 20, 120, 240,
                          ((i << 6) + p->direction - 32) & 255);
    }
}

struct S {
    u8 f0[0x48];
    s16 a48;
    s16 a4a;
    s16 a4c;
    u8 g0[0xB39 - 0x4E];
    u8 b39;
    u8 b3a;
    u8 f1;
    u8 b3c;
    u8 b3d;
    u8 b3e;
    u8 b3f;
    u8 b40;
    u8 b41;
    u8 b42;
    u8 b43;
    u8 f2;
    u8 b45;
    u8 g1[0x1124 - 0xB46];
    s16 x;
    s16 y;
    s16 z;
};

void Armor_UpdatePairedProjectileAttack(struct S *p)
{
    u8 s = p->b3d;
    switch (s) {
        case 0:
            if (Armor_TryStartAction(p, 0xa)) {
                p->b3d = 1;
                p->b3e = 0;
            }
            break;
        case 1:
            if (DirectionalActor_TryBeginState(p, 0xc)) {
                p->b3d = 2;
                p->b3e = 0;
                Armor_SpawnPairedProjectiles(p);
            }
            break;
        case 2:
            if (p->b40 == 0xff)
                p->b3d = 0xff;
            break;
    }
}

struct ArmorScriptedActor {
    u8 pad0[0x48];
    s16 x, y, z;
    u8 pad4E[0xb3d - 0x4e];
    u8 state, timer;
    u8 padB3F;
    u8 animationState;
    u8 padB41[0xb54 - 0xb41];
    u32 attackScript;
};

void Script_Call(u32, void *);

void Armor_UpdateScriptedAttack(struct ArmorScriptedActor *p)
{
    s32 values[3];
    struct ScriptCallArguments args;
    switch (p->state) {
        case 0:
            if (Armor_TryStartAction(p, 10)) {
                p->state = 1;
                p->timer = 0;
            }
            break;
        case 1:
            if (DirectionalActor_TryBeginState(p, 12)) {
                u32 script;
                p->state = 2;
                p->timer = 0;
                script = p->attackScript;
                if (script) {
                    args.count = 3;
                    args.values = values;
                    values[0] = p->x;
                    values[1] = p->y;
                    values[2] = p->z;
                    Script_Call(script, &args);
                }
            }
            break;
        case 2:
            if (p->animationState == 255)
                p->state = 255;
            break;
    }
}

void SpriteColliderGroup_ActivateParts(void *, s32);

void Armor_UpdateDelayedAction12(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            if (Armor_TryStartAction(p, 0xa)) {
                p->phase = 1;
                p->phaseTimer = 0;
            }
            break;
        case 1:
            if (p->actionState == 0xff) {
                SpriteColliderGroup_ActivateParts(p->parts, 0x64);
                if (p->phaseTimer > 0x13) {
                    if (Armor_TryStartAction(p, 0xc))
                        p->phase = 3;
                }
            }
            break;
        case 3:
            if (p->actionState == 0xff)
                p->phase = 0xff;
            break;
    }
}

void Armor_UpdateAction13Transition(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            if (DirectionalActor_TryBeginState(p, 0xd))
                p->phase = 1;
            break;
        case 1:
            if (p->actionState == 0xff)
                ActorController_SetBehavior(p, 0xb);
            break;
    }
}

void Armor_StartAction14(struct ArmorActionController *p)
{
    if (p->phase == 0) {
        if (DirectionalActor_TryBeginState(p, 0xe) != 0)
            p->phase = 0xff;
    }
}

struct ArmorTargetFacingActor {
    u8 pad0[0x18];
    u8 navigation[0x30];
    s16 position[3];
    u8 pad4E[0xb39 - 0x4e];
    u8 direction;
    u8 padB3A[3];
    u8 state, timer;
};

s32 Terrain_ApplyBlocked(void *, void *, struct PackedContactVector *);

u32 NavMesh_SteerCardinal(void *, void *, u32, u32);

void Armor_UpdateTargetFacing(struct ArmorTargetFacingActor *p)
{
    struct PackedContactVector pos;
    if ((p->timer & 3) == 0) {
        pos.x = gGameState->positionX;
        pos.y = gGameState->positionY;
        pos.z = gGameState->positionZ;
        Terrain_ApplyBlocked(p->navigation, p->position, &pos);
    }
    NavMesh_SteerCardinal(p->navigation, p->position, p->direction, 0x40);
    if (p->state == 0) {
        if (DirectionalActor_TryBeginState(p, 0x1c))
            p->state = 255;
    }
}

void Armor_UpdateAction15(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            if (DirectionalActor_TryBeginState(p, 0xf) != 0)
                p->phase = 1;
            break;
        case 1:
            if (p->actionState == 0xff)
                p->phase = 0xff;
            break;
    }
}

struct ArmorAction16Actor {
    u8 f0[0x48];
    s16 a48;
    s16 a4a;
    s16 a4c;
    u8 g0[0xB3A - 0x4E];
    u8 b3a;
    u8 f1;
    u8 b3c;
    u8 b3d;
    u8 b3e;
    u8 b3f;
    u8 b40;
    u8 f2[4];
    u8 b45;
    u8 g1[0x1124 - 0xB46];
    s16 x;
    s16 y;
    s16 z;
};

void Armor_UpdateAction16Transition(struct ArmorAction16Actor *p)
{
    switch (p->b3d) {
        case 0:
            ActorController_ForceAction(p, 0x10);
            p->b3d = 1;
            break;
        case 1:
            if (p->b40 == 0xff)
                ActorController_SetBehavior(p, 0xb);
            break;
    }
}

void Armor_UpdateAction17(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            ActorController_ForceAction(p, 0x11);
            p->phase = 1;
            break;
        case 1:
            if (p->actionState == 0xff)
                p->phase = 0xff;
            break;
    }
}

void Armor_UpdateAction4(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            ActorController_ForceAction(p, 4);
            p->phase = 1;
            break;
        case 1:
            if (p->actionState == 0xff)
                p->phase = 0xff;
            break;
    }
}

void Armor_UpdateAction5(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            ActorController_ForceAction(p, 5);
            p->phase = 1;
            break;
        case 1:
            if (p->actionState == 0xff)
                p->phase = 0xff;
            break;
    }
}

void Armor_StartAction4(struct E *p)
{
    if (p->a == 0) {
        ActorController_ForceAction(p, 4);
        p->a = 1;
    }
}

struct ArmorDefeatActor {
    u8 pad0[0x48];
    s16 x, y, z;
    u8 pad4E[0xb18 - 0x4e];
    u32 scriptValue;
    u8 padB1C[0xb2a - 0xb1c];
    s16 rewardId;
    u8 padB2C[2];
    s16 scriptParam;
    u8 padB30[8];
    u8 variant;
    u8 padB39[0xb4c - 0xb39];
    u32 defeatScript;
};

extern u32 gPlayerSlotStatus[4];

static const u8 sArmorBestiaryEntryByVariant[] = {0x34, 0x35, 0x3C, 0x3D, 0x3A, 0x3B, 0x36, 0x37,
                                                  0x38, 0x39, 0x40, 0x40, 0x3E, 0x3F, 0x3E, 0x3F};

void Player_AddExperience(s32);

void Bestiary_UnlockEntry(u32);

void Script_Call(u32, void *);

void Task_Kill(void *);

#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))

static inline u32 Armor_TestDefeatBlocked(void)
{
    u32 mask = 4;
    return gPlayerSlotStatus[0] & mask;
}

void Armor_FinalizeDefeat(struct ArmorDefeatActor *p)
{
    s32 values[8];
    struct ScriptCallArguments args;
    u32 mask = 0x400;
    if (!((gEngineFlags | gScenePauseFlags) & mask) && !Armor_TestDefeatBlocked()) {
        s32 v;
        Player_AddExperience(p->rewardId);
        H(gGameState, 0x87c) = H(gGameState, 0x87c) < 9999 ? H(gGameState, 0x87c) + 1 : 9999;
        H(gGameState, 0x538) = H(gGameState, 0x538) < 9999 ? H(gGameState, 0x538) + 1 : 9999;
        H(gGameState, 0x57e) = H(gGameState, 0x57e) < 9999 ? H(gGameState, 0x57e) + 1 : 9999;
        v = H(gGameState, 0x58c) + 1;
        if (v > 9999)
            v = 9999;
        else if (v < 0)
            v = 0;
        H(gGameState, 0x58c) = v;
        Bestiary_UnlockEntry(sArmorBestiaryEntryByVariant[p->variant]);
        if (p->defeatScript) {
            args.count = 8;
            args.values = values;
            values[0] = p->x;
            values[1] = p->y;
            values[2] = p->z;
            values[3] = 0;
            values[4] = 0;
            values[5] = 0;
            values[6] = p->scriptParam;
            values[7] = p->scriptValue;
            Script_Call(p->defeatScript, &args);
        }
    }
    Task_Kill(p);
}

struct ArmorDeathActor {
    u8 f0[0xB3D];
    u8 b3d;
    u8 f1[2];
    u8 b40;
};

void Armor_UpdateDeathSequence(struct ArmorDeathActor *p)
{
    switch (p->b3d) {
        case 0:
            ActorController_ForceAction(p, 4);
            p->b3d = 1;
            break;
        case 1:
            if (p->b40 == 0xff) {
                DirectionalActor_TryBeginState(p, 0x12);
                p->b3d = 2;
            }
            break;
        case 2:
            if (p->b40 == 0xff) {
                p->b3d = 0xff;
                Armor_FinalizeDefeat(p);
            }
            break;
    }
}
