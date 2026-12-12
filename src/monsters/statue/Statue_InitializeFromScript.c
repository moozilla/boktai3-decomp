#include "monsters/statue.h"
#include "engine/math/scene_vec.h"
#include "engine/engine_globals.h"
#include "scene/terrain/terrain_cell_probe.h"
#include "player/cutscene/player_cue_sequence.h"
void Statue_InitCollider(struct Statue *);
void Statue_UpdateAttack(void);
s32 Script_GetValueSafe(void);
void Statue_ReadScriptValueList(struct Statue *);
void TerrainModifiers_RegisterCell(void *, s32, s32, s32, s32, s32);
void SceneBody_Init(void *, void *, void *, u32, u32, void *);
void SceneBody_SetSprite(void *, void *);
void TerrainOverlay_QueueAddActor(void *);
// confidence=low: parses the spawn script (position, attack, health, timing keywords), loads
// graphics and the first animation frame, and installs the idle callback.
s32 Statue_InitializeFromScript(struct Statue *statue, void *parent)
{
    if (Script_SeekToKeyword('p')) {
        statue->initialPosition.x = Script_GetValue();
        statue->initialPosition.y = Script_GetValue();
        statue->initialPosition.z = Script_GetValue();
    }
    if (Script_SeekToKeyword('a')) {
        statue->attackX = Script_GetValue();
        statue->attackY = Script_GetValue();
        statue->attackZ = Script_GetValue();
        statue->unknown136 = Script_GetValue();
    } else {
        statue->attackX = 30;
        statue->attackY = 30;
        statue->attackZ = 30;
        statue->unknown136 = 24;
    }
    if (Script_SeekToKeyword('l')) {
        statue->hp = statue->maxHp = Script_GetValue();
        if (statue->hp < 0)
            statue->initialDead = 1;
    } else {
        statue->maxHp = 120;
        statue->hp = 120;
    }
    if (Script_SeekToKeyword('d'))
        statue->terrainEnabled = Script_GetValue();
    if (Script_SeekToKeyword('i'))
        statue->attackInterval = Script_GetValue();
    else
        statue->attackInterval = 60;
    if (Script_SeekToKeyword('h')) {
        statue->facing = Script_GetValue();
        statue->facing = ((s8)statue->facing - 1) / 2;
        if (statue->facing > 3)
            statue->facing = 1;
    } else
        statue->facing = 1;
    if (Script_SeekToKeyword('r'))
        statue->scriptValues = Script_GetValueSafe();
    if (Script_SeekToKeyword('S'))
        statue->showTerrainBody = Script_GetValue();
    if (Script_SeekToKeyword('z')) {
        statue->bodyReactionFlags = Script_GetValue();
        statue->bodyRewardFlags = Script_GetValue();
    }
    if (Script_SeekToKeyword('g'))
        statue->hudStyle = Script_GetValue();
    else
        statue->hudStyle = 2;
    if (Script_SeekToKeyword('D'))
        statue->unknown14C = Script_GetValue();
    if (Script_SeekToKeyword('G')) {
        statue->unknown168 = Script_GetValue();
        statue->unknown16C = Script_GetValue();
        statue->unknown170 = Script_GetValue();
    }
    if (Script_SeekToKeyword('X')) {
        statue->unknown158 = Script_GetValue();
        statue->unknown15A = Script_GetValue();
    }
    if (Script_SeekToKeyword('V')) {
        statue->hudTime = Script_GetValue();
        if (statue->hudTime > 99)
            statue->hudTime = 99;
        if (statue->hudTime <= 0)
            statue->hudTime = 1;
    } else
        statue->hudTime = 0;
    statue->owner = parent;
    AnimData_Load(&statue->graphics, 0x7e82);
    Sprite_Init(&statue->sprite, &statue->graphics, 1);
    statue->sprite.position = statue->initialPosition;
    AnimData_SelectPaletteBank(&statue->graphics, 0x225);
    statue->resource = ScriptProc_Start(0x922e, 0xfa45);
    if (!statue->initialDead) {
        Anim_SetSequence(&statue->sequence, statue->resource, 0, statue->facing, 0);
    } else {
        statue->dead = 1;
        Anim_SetSequence(&statue->sequence, statue->resource, 1, statue->facing, 0);
    }
    PlayerCue_StepSequence(&statue->sprite, &statue->sequence);
    if (!statue->initialDead)
        Statue_InitCollider(statue);
    if (statue->terrainEnabled && !statue->initialDead) {
        TerrainModifiers_RegisterCell(statue->terrain,
                                      cellIndexAt((struct Pos16 *)&statue->sprite.position), 0,
                                      statue->sprite.position.y >> 8, 0, 1);
    }
    if (statue->showTerrainBody) {
        SceneBody_Init(statue->terrainBody, statue->owner, &statue->sprite.position, 0, 4, statue);
        SceneBody_SetSprite(statue->terrainBody, &statue->sprite);
        TerrainOverlay_QueueAddActor(statue->terrainBody);
    }
    if (statue->scriptValues)
        Statue_ReadScriptValueList(statue);
    statue->update = Statue_UpdateAttack;
#ifdef UBFIX
    // falls off the end with r0 left over from its last statement; the creator only tests
    // < 0, and this initializer has no failure path here
    return 0;
#endif
}
