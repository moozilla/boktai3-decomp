#include "system/game_state/enemy_defeats.h"
#include "global.h"
#include "monsters/armor/armor_action.h"
#include "monsters/armor/armor_player_status.h"
#include "monsters/armor/scene_combat_actor.h"
#include "player/player.h"
#include "engine/ram.h"
#include "engine/engine_pause.h"
#include "script/script_call_arguments_layout.h"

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
            s32 angle = Math_Atan2(gGameState->positionX - p->body.position.x,
                                   gGameState->positionZ - p->body.position.z);
            angle = (angle + 0x20) & 0xc0;
            if (p->heading != angle)
                ActorController_StartTurn(p, angle);
            else if (Armor_TryStartAction(p, ARMOR_ACTION_SWING))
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
            else if (Armor_TryStartAction(p, ARMOR_ACTION_SLAM))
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
            else if (Armor_TryStartAction(p, ARMOR_ACTION_SLAM_FORWARD))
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
        if (Armor_TryStartAction(p, ARMOR_ACTION_SPIN) != 0)
            p->phase = 0xff;
    }
}

void Armor_UpdateAction8(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            if (Armor_TryStartAction(p, ARMOR_ACTION_FACE_DOWN) != 0)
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
            if (Armor_TryStartAction(p, ARMOR_ACTION_POSE_FLASH)) {
                p->b3d = 1;
                p->b3e = 0;
            }
            break;
        case 1:
            if (DirectionalActor_TryBeginState(p, ARMOR_ACTION_POSE_PALETTE)) {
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

void Armor_UpdateScriptedAttack(struct ArmorScriptedActor *p)
{
    s32 values[3];
    struct ScriptCallArguments args;
    switch (p->state) {
        case 0:
            if (Armor_TryStartAction(p, ARMOR_ACTION_POSE_FLASH)) {
                p->state = 1;
                p->timer = 0;
            }
            break;
        case 1:
            if (DirectionalActor_TryBeginState(p, ARMOR_ACTION_POSE_PALETTE)) {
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
            if (Armor_TryStartAction(p, ARMOR_ACTION_POSE_FLASH)) {
                p->phase = 1;
                p->phaseTimer = 0;
            }
            break;
        case 1:
            if (p->actionState == 0xff) {
                SpriteColliderGroup_ActivateParts(p->parts, 0x64);
                if (p->phaseTimer > 0x13) {
                    if (Armor_TryStartAction(p, ARMOR_ACTION_POSE_PALETTE))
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
            if (DirectionalActor_TryBeginState(p, ARMOR_ACTION_GUARD))
                p->phase = 1;
            break;
        case 1:
            if (p->actionState == 0xff)
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD_HOLD);
            break;
    }
}

void Armor_StartAction14(struct ArmorActionController *p)
{
    if (p->phase == 0) {
        if (DirectionalActor_TryBeginState(p, ARMOR_ACTION_GUARD_HOLD) != 0)
            p->phase = 0xff;
    }
}

void Armor_UpdateTargetFacing(struct SceneCombatActor *actor)
{
    struct ContactPosition pos;
    if ((actor->behaviorCounter & 3) == 0) {
        pos.x = gGameState->positionX;
        pos.y = gGameState->positionY;
        pos.z = gGameState->positionZ;
        Terrain_ApplyBlocked(&actor->navigation, &actor->body.position, &pos);
    }
    NavMesh_SteerCardinal(&actor->navigation, &actor->body.position, actor->heading, 0x40);
    if (actor->behaviorPhase == 0) {
        if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_GLIDE))
            actor->behaviorPhase = 255;
    }
}

void Armor_UpdateAction15(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            if (DirectionalActor_TryBeginState(p, ARMOR_ACTION_GUARD_SILENT) != 0)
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
            ActorController_ForceAction(p, ARMOR_ACTION_GUARD_SLOW);
            p->b3d = 1;
            break;
        case 1:
            if (p->b40 == 0xff)
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD_HOLD);
            break;
    }
}

void Armor_UpdateAction17(struct ArmorActionController *p)
{
    switch (p->phase) {
        case 0:
            ActorController_ForceAction(p, ARMOR_ACTION_SHED_ARMOR);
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
            ActorController_ForceAction(p, ARMOR_ACTION_RESET);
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
            ActorController_ForceAction(p, ARMOR_ACTION_RESET_FAST);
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
        ActorController_ForceAction(p, ARMOR_ACTION_RESET);
        p->a = 1;
    }
}

static const u8 sArmorBestiaryEntryByVariant[] = {0x34, 0x35, 0x3C, 0x3D, 0x3A, 0x3B, 0x36, 0x37,
                                                  0x38, 0x39, 0x40, 0x40, 0x3E, 0x3F, 0x3E, 0x3F};

void Player_AddExperience(s32);

void Bestiary_UnlockEntry(u32);

void Armor_FinalizeDefeat(struct SceneCombatActor *p)
{
    s32 values[8];
    struct ScriptCallArguments args;
    if (!Engine_PauseBits(0x400) && !Armor_IsPlayerSlotActionBlocked()) {
        Player_AddExperience(p->rewardId);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(0x100, &gGameState->defeats.armor);
        Bestiary_UnlockEntry(sArmorBestiaryEntryByVariant[p->kind]);
        if (p->defeatScript) {
            args.count = 8;
            args.values = values;
            values[0] = p->body.position.x;
            values[1] = p->body.position.y;
            values[2] = p->body.position.z;
            values[3] = 0;
            values[4] = 0;
            values[5] = 0;
            values[6] = p->lastContactFlags;
            values[7] = p->actorId;
            Script_Call(p->defeatScript, &args);
        }
    }
    Task_Kill(p);
}

void Armor_UpdateDeathSequence(struct SceneCombatActor *p)
{
    switch (p->behaviorPhase) {
        case 0:
            ActorController_ForceAction(p, ARMOR_ACTION_RESET);
            p->behaviorPhase = 1;
            break;
        case 1:
            if (p->actionPhase == 0xff) {
                DirectionalActor_TryBeginState(p, ARMOR_ACTION_DEFEAT);
                p->behaviorPhase = 2;
            }
            break;
        case 2:
            if (p->actionPhase == 0xff) {
                p->behaviorPhase = 0xff;
                Armor_FinalizeDefeat(p);
            }
            break;
    }
}
