#include "objects/moving_platforms/named_actor_commands.h"

/* MovingPlatform_ResetManager: Clears the singleton named object manager pointer */

void MovingPlatform_ResetManager(void)
{
    gNamedActorManager = 0;
}

void MovingPlatformActor_SetFlag20FromScript(void)
{
    s32 name = Script_GetKeywordValue('n', 0);
    struct NamedObject *actor;
    if (gNamedActorManager && name) {
        actor = MovingPlatform_FindByName(name);
        if (actor)
            MovingPlatform_EnableFlags(0x20, actor);
    }
}

/* Provisional ActorGroup names: static behavior established; semantic ownership tentative. */

static inline u8 HasBit(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}

s32 MovingPlatform_GetSelectedMemberId(void)
{
    struct NamedObjectManager *group;
    struct NamedObject *member;
    s32 i;
    if (!gNamedActorManager)
        goto fail;
    group = gNamedActorManager;
    if (!group->used)
        goto fail;
    if (TetherActor_TestStatusFlags(1))
        goto scan;
    goto fail;
found:
    return member->name;
scan:
    for (i = 0; i < 12; i++) {
        if (HasBit(group->used, 1 << i)) {
            member = &group->slots[i];
            if (HasBit((u16)member->flags, 0x10))
                goto found;
        }
    }
fail:
    return -1;
}

void MovingPlatformActor_SetMoveModeFromScript(void)
{
    s32 mode = Script_GetKeywordValue('m', 1);
    s32 name = Script_GetKeywordValue('n', 0);
    struct NamedObject *actor;

    if (gNamedActorManager && name) {
        actor = MovingPlatform_FindByName(name);
        if (actor && (actor->field_E0 & 2)) {

            actor->state = 2;
            if (mode == 4) {
                MovingPlatform_DisableFlags(2, actor);
                MovingPlatform_EnableFlags(mode, actor);
            } else {
                MovingPlatform_DisableFlags(4, actor);
                if (mode == 2)
                    MovingPlatform_EnableFlags(mode, actor);
                else
                    MovingPlatform_DisableFlags(2, actor);
                MovingPlatformActor_PlayMovementSound(actor);
            }
        }
    }
}

void MovingPlatformActor_SetModeFromScript(void)
{
    s32 name = Script_GetKeywordValue('n', 0);

    if (gNamedActorManager && name) {
        struct NamedObject *actor = MovingPlatform_FindByName(name);

        actor->field_E0 = Script_GetKeywordValue('m', -1);
    }
}

/* Provisional ActorGroup names: static behavior established; semantic ownership tentative. */

static inline u8 MemberHasBit(struct NamedObject *m, u32 mask)
{
    if ((u16)m->flags & mask)
        return 1;
    return 0;
}

void MovingPlatform_RemoveFromScript(void)
{
    s32 name = Script_GetKeywordValue('n', 0);
    struct NamedObject *member;
    struct NamedObjectManager *group;
    if (gNamedActorManager && name) {
        member = MovingPlatform_FindByName(name);
        group = gNamedActorManager;
        if (MemberHasBit(member, 1)) {
            TerrainModifiers_UnregisterCell(&member->registration);
            MovingPlatform_DisableFlags(1, member);
        }
        MovingPlatform_ReleaseMember(member);
        SceneBody_Unregister(&member->body);
        member->name = 0;
        member->state = 6;
        Sprite_Remove(member);
        {
            s32 index = member->index;
            group->used &= ~(1 << index);
        }
        member->index = -1;
    }
}

void Route_Start(void *route, u32 id, u32 point, u32 mode);

static inline u8 optionalByte(void)
{
    u8 value;
    if (Script_GetPc())
        value = Script_GetValue();
    else
        value = 0;
    return value;
}

/* Script: actor -n (looked up by MovingPlatform_FindByName) starts following route -r id mode
   (Route_Start on its route block at +0xF4, which +0x128 then points to). */

void MovingPlatformActor_SetRouteFromScript(void)
{
    s32 name = Script_GetKeywordValue('n', 0);
    struct NamedObject *actor;
    u32 id, point, mode;
    if (gNamedActorManager && name) {
        actor = MovingPlatform_FindByName(name);
        id = 0;
        point = 0;
        mode = 0;
        if (Script_SeekToKeyword('r')) {
            id = optionalByte();
            point = 0;
            mode = optionalByte();
        }
        Route_Start(&actor->route, id, point, mode);
        actor->body.currentRoute = &actor->route;
    }
}

void MovingPlatform_SetPaletteFromScript(void)
{
    s32 name = Script_GetKeywordValue('n', 0);
    struct NamedObject *actor;
    if (gNamedActorManager && name && (actor = MovingPlatform_FindByName(name))) {
        s32 c = Script_GetKeywordValue('c', 0);
        AnimData_SelectPaletteBank(actor->anim, c + 0x23F);
    }
}

void MovingPlatformActor_SetSpeedFromScript(void)
{
    s32 name = Script_GetKeywordValue('n', 0);
    struct NamedObject *actor;
    if (gNamedActorManager && name) {
        actor = MovingPlatform_FindByName(name);
        if (actor) {
            s32 speed = Script_GetKeywordValue('s', 6);
            actor->speed = speed;
        }
    }
}

/* Script: undoes a named object's follow (-f in MovingPlatform_CreateFromScript):
   clears the manager's +0x1370, resets the player's +0x40, Player_ClearAttachmentFlags and
   clears the follow flags (tentative). */

void MovingPlatform_ReleaseFromScript(void)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    struct NamedObject *actor = MovingPlatform_GetFollowTarget();
    manager->followName = 0;
    {
        struct Player *player = gPlayers[0];
        player->followTarget = &player->movementContactFlags;
        Player_ClearAttachmentFlags(player, 1);
    }
    MovingPlatform_DisableFlags(8, actor);
    gPlayers[0]->shadow[1] &= 0xFE;
}

/* Script: for actor -n, a positive -h goes to +0xD8 and a positive -l to
   +0xD4 (tentative: high and low limits). */

void MovingPlatformActor_SetRangeFromScript(void)
{
    s32 name = Script_GetKeywordValue('n', 0);
    struct NamedObject *actor;
    if (gNamedActorManager && name) {
        actor = MovingPlatform_FindByName(name);
        if (actor) {
            s32 h = Script_GetKeywordValue('h', -1);
            s32 l = Script_GetKeywordValue('l', -1);
            if (h > 0)
                actor->upperHeight = h;
            if (l > 0)
                actor->lowerHeight = l;
        }
    }
}

void MovingPlatformActor_ClearScriptLatch(void)
{
    s32 r = Script_GetKeywordValue(0x6e, 0);
    if (gNamedActorManager != 0 && r != 0) {
        struct NamedObject *p = MovingPlatform_FindByName(r);
        if (p != 0) {
            u16 *q = (u16 *)&p->flags;
            u32 m = 0xFFFFEFFF;
            *q = m & *q;
        }
    }
}

struct ContactPosition *MovingPlatform_GetPositionByName(u32 key)
{
    struct NamedObject *actor;

    if (gNamedActorManager && key) {
        actor = MovingPlatform_FindByName(key);
        if (actor) {
            return &actor->body.position;
        }
    }
    return 0;
}

struct ContactPosition *MovingPlatform_GetPosition(struct NamedObject *object)
{
    if (gNamedActorManager == 0)
        return 0;
    return &object->body.position;
}

u32 Player_TestAttachmentFlags(void *, u32);

static inline u32 Attributes(s32 cell)
{
    return ((struct ShadowTerrainCell *)SceneActorTerrain_GetCell(cell))->flags;
}

static inline u8 CanExit(s32 cell, s32 height)
{
    if ((*SceneActorTerrain_GetCell(cell) & 15) != height || (Attributes(cell) & 0xC3))
        return 0;
    return 1;
}

static inline u8 PlayExit(s32 cell, s32 height)
{
    if (CanExit(cell, height)) {
        Sound_PlaySong(0x151);
        return 1;
    }
    return 0;
}

void MovingPlatform_PlayAdjacentExitSound(struct NamedObject *object)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    s32 x, z, cell, height;
    if (!manager)
        return;
    if (!(object->field_E0 & 0x10)) {
        if (!Player_TestAttachmentFlags(gPlayers[0], 1))
            return;
        if (manager->followName != object->name)
            return;
        if (object->field_E0 & 4)
            return;
    }
    {
        u16 *position = (u16 *)&object->body.position;
        x = (s16)position[0] >> 8;
        z = (s16)position[2] >> 8;
    }
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[z] + x;
    height = object->body.position.y >> 8;
    if (PlayExit(cell + 1, height))
        return;
    if (PlayExit(cell - 1, height))
        return;
    if (PlayExit(cell + SceneActorTerrain_Width(), height))
        return;
    if (CanExit(cell - SceneActorTerrain_Width(), height))
        Sound_PlaySong(0x151);
}
