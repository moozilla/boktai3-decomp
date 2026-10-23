#include "global.h"
struct Weather {
    u8 pad[29];
    u8 state;
    u8 pad1e[62];
    u32 frame;
};
extern int (*const gUnk_08604C80[])(struct Weather *);
extern u8 *gUnk_02000710;
extern int gUnk_02000088, gUnk_02000478;
void Weather_UpdateTilemapScroll(void *);
void WeatherParticles_Update(void *);
int Weather_Update(struct Weather *p)
{
    int (*f)(struct Weather *) = gUnk_08604C80[p->state];
    if (f)
        f(p);
    if (p->state > 1)
        Weather_UpdateTilemapScroll(p);
    if (p->state == 3) {
        *(s16 *)(gUnk_02000710 + 0x87a) = 32767;
        gUnk_02000088 = 1;
    } else {
        if (*(s16 *)(gUnk_02000710 + 0x87a) > 0)
            (*(s16 *)(gUnk_02000710 + 0x87a))--;
        gUnk_02000088 = 0;
    }
    if (gUnk_02000478 > 0)
        gUnk_02000478--;
    WeatherParticles_Update(p);
    p->frame++;
    return 0;
}
