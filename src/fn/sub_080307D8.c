#include "global.h"
struct Vec {
    s16 x, y, z, pad;
};
struct Player {
    u8 pad[0x30];
    struct Vec pos;
};
struct Actor {
    u8 pad[0x2e0];
    void (*destroy)(void *, struct Actor *);
    u8 pad2e4[8];
    struct Actor *prev;
};
struct Manager {
    u8 pad0[0x18];
    u32 ticks;
    struct Actor *head;
    u8 changed, previous, phase;
    volatile u8 frame;
    u8 event, pad25[3];
    u32 buffer, count[2];
    u8 pad34[0x400];
    struct Vec *target;
    struct Player *player;
};
extern struct Manager *gUnk_02000480;
extern struct Player *gUnk_02000580[4];
int Weather_GetType(void);
int SunClock_GetBaseHour(void);
int SunClock_GetBaseMinute(void);
void Actor_RunCallbacks(void *, struct Actor *);
void SceneActorAnimation_UpdateInteractionCue(struct Manager *);
void SceneActorAnimation_EmitTowardNearbyActors(void *);
int Actor_Destroy(struct Actor *);
int SceneActorManager_Destroy(struct Manager *m)
{
    struct Actor *p = m->head;
    while (p) {
        struct Actor *prev = p->prev;
        if (p->destroy)
            p->destroy(m, p);
        Actor_Destroy(p);
        p = prev;
    }
    return (gUnk_02000480 = 0);
}
