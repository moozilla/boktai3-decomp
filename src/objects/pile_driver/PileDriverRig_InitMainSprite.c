#include "objects/pile_driver/pile_driver_rig_setup.h"
void PileDriverRig_InitMainSprite(struct PileDriverRig *rig)
{
    struct SceneRigSprite *sprite = &rig->main.render;
    void *resource;
    AnimData_Load(sprite->graphics, (u16)String_Hash(gPileDriverRigModelName));
    Sprite_Init(sprite, sprite->graphics, 0);
    sprite->frame = 0;
    sprite->renderMode = 1;
    sprite->position = rig->position;
    resource = ScriptProc_Start(0x922E, String_Hash(gPileDriverRigAnimationName));
    sprite->animationResource = resource;
    Anim_SetSequence(&sprite->sequence, resource, 0, 0, 0);
}
