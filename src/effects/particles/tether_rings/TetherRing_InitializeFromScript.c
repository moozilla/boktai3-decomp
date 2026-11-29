#include "effects/particles/proximity_emitter.h"
#include "scene/terrain/terrain_sampling.h"
s32 TetherRing_InitializeFromScript(struct ProximityEmitter *emitter, u32 unused1, u32 unused2)
{
    struct ContactSwarmSprite *primary;
    struct ContactSwarmSprite *secondary;

    if (Script_SeekToKeyword('p')) {
        emitter->position.x = Script_GetValue();
        emitter->position.y = Script_GetValue();
        emitter->position.z = Script_GetValue();
        emitter->position.y = Terrain_SampleHeight(&emitter->position);
    } else {
        emitter->position.x = 0;
        emitter->position.y = 0;
        emitter->position.z = 0;
    }
    AnimData_Load(&emitter->primary.graphics, 0xBA8);
    primary = &emitter->primary.sprite;
    Sprite_Init(primary, &emitter->primary.graphics, 0);
    primary->frame = 0;
    AnimData_SelectPaletteBank(&emitter->primary.graphics, 0xA2);
    emitter->primary.sprite.flags |= 0x200;
    emitter->primary.sprite.priority = 3;
    emitter->primary.sprite.position = emitter->position;
    emitter->primary.sprite.position.y += 30;
    AnimData_Load(&emitter->secondary.graphics, 0xBA8);
    secondary = &emitter->secondary.sprite;
    Sprite_Init(secondary, &emitter->secondary.graphics, 0);
    secondary->frame = 0;
    AnimData_SelectPaletteBank(&emitter->secondary.graphics, 0xA0);
    emitter->secondary.sprite.flags |= 0x400;
    emitter->secondary.sprite.priority = 3;
    emitter->secondary.sprite.position = emitter->position;
    TetherRing_InitializeParticles(emitter);
    if (Script_SeekToKeyword('m') && Script_GetValue()) {
        emitter->primary.sprite.flags |= 1;
        emitter->secondary.sprite.flags |= 1;
        emitter->update = TetherRing_TickGrow;
        Sound_PlaySong(0x15E);
    } else
        emitter->update = TetherRing_TickActive;
    emitter->stateFrame = 0;
    if (TetherRing_IsTetherNearby(emitter))
        emitter->nearby = 1;
    else
        emitter->nearby = 0;
    if (Script_SeekToKeyword('i'))
        emitter->enterScriptId = Script_GetValue();
    else
        emitter->enterScriptId = 0;
    if (Script_SeekToKeyword('o'))
        emitter->leaveScriptId = Script_GetValue();
    else
        emitter->leaveScriptId = 0;
    if (TetherRing_IsTetherNearby(emitter)) {
        emitter->nearby = 1;
        TetherActor_RequestPaletteBlend(1);
    } else {
        emitter->nearby = 0;
        TetherActor_RequestPaletteBlend(0);
    }
    return 0;
}
