void PileDriverRig_TickSecondarySprites(struct PileDriverRig *rig, u32 palette)
{
    s32 i;
    for (i = 0; i < 6; i++) {
        struct SceneRigSprite *sprite = &rig->secondary[i];
        struct ContactPackedVector base;
        s32 near = i + 2;
        s32 far = 8 - near;
        s32 lift = scale5(3 * ((rig->position.y - rig->origin.y) * far));
        s32 radius;
        base.x = scale3(rig->position.x * near + rig->origin.x * far) + lift;
        base.y = scale3(rig->position.y * near + rig->origin.y * far);
        base.z = scale3(rig->position.z * near + rig->origin.z * far) + lift;
        radius = scale12(gUnk_086149C4[((sprite->randomPhase & 255) + 64) & 255] * (i * 4 + 24));
        sprite->position.x = base.x + scale12(gUnk_086149C4[(sprite->phase + 64) & 255] * radius);
        sprite->position.y = base.y;
        sprite->position.z = base.z + scale12(gUnk_086149C4[sprite->phase & 255] * radius);
        sprite->phase = (sprite->phase + 3) & 255;
        sprite->randomPhase += 5;
        PileDriverRig_StepSprite(sprite);
        AnimData_SelectPaletteBank(sprite->graphics, palette);
    }
}
