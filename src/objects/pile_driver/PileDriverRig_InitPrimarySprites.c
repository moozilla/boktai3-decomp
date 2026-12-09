#include "objects/pile_driver/pile_driver_rig_setup.h"
#include "engine/math/monster_particle_random.h"

void PileDriverRig_InitPrimarySprites(struct PileDriverRig *rig)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        struct SceneRigSprite *sprite = &rig->primary[i];
        struct SceneRigSprite *animated = sprite;
        union {
            void *graphics;
            const u16 *table;
        } work;
        work.graphics = sprite->graphics;
        AnimData_Load(work.graphics, (u16)String_Hash(PileDriverRig_ModelName));
        if (i & 1)
            Sprite_Init(sprite, work.graphics, 512);
        else
            Sprite_Init(sprite, work.graphics, 1024);
        sprite->frame = 0;
        sprite->renderMode = 1;
        sprite->position = rig->position;
        animated->phase = i << 5;
        work.table = gRandomTable;
        animated->randomPhase = (u8)ParticleRandom_ReadDirectSample(work.table);
        animated->animationResource = ScriptProc_Start(0x922E, (u16)String_Hash(PileDriverRig_AnimationName));
        Anim_SetSequence(&animated->sequence, animated->animationResource,
                         (u16)(Mod(ParticleRandom_ReadDirectSample(work.table), 3) + 1), 0, 0);
        if (ParticleRandom_ReadDirectSample(work.table) & 1)
            sprite->flags |= 4;
    }
}
