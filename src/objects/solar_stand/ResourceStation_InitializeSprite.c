#include "objects/solar_stand/resource_station.h"
void AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void ResourceStation_InitializeSprite(struct ResourceStation *station)
{
    struct ResourceStationSprite *sprite = &station->sprite;
    u8 *graphics = station->graphics;
    s32 mirrored;
    AnimData_Load(graphics, 0xa47c);
    Sprite_Init(sprite, graphics, 0);
    sprite->frame = 0;
    if (Script_SeekToKeyword('p')) {
        sprite->position.x = Script_GetValue();
        sprite->position.y = Script_GetValue();
        sprite->position.z = Script_GetValue();
    } else {
        sprite->position.x = 0;
        sprite->position.y = 0;
        sprite->position.z = 0;
    }
    mirrored = Script_SeekToKeyword('f');
    if (mirrored) {
        mirrored = Script_GetValue();
        if (mirrored)
            mirrored = 4;
    }
    sprite->flags = mirrored;
}
