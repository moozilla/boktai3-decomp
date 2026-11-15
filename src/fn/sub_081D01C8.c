// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "render.h"
/* NPC scene commands select movement, facing, state transitions, palette
 * changes, placement, and attachment effects. */

struct Message {
    u8 unk_00[4];
    u32 flags : 16;
    u32 command : 8;
    u32 unk_07 : 8;
    s16 params[3];
};

typedef struct {
    u16 id;
    u8 unk[4];
    u8 count[2];
    struct Message *messages[2][4];
    u8 pad[8];
    void *next;
} Entry;

struct Vec {
    s16 x, y, z, w;
};

struct Sub {
    u8 pad0[0xD];
    u8 flag;
    u16 h2E;
};

struct Display {
    u8 unk_00[0xC];
    u8 *palette;
};

struct SceneNpc {
    u8 pad0[2];
    u8 state, entered, sub;
    u8 pad5[3];
    u8 changed;
    u8 pad9[3];
    u16 flags;
    u8 padE[0x14 - 0xE];
    u32 timer;
    u8 pad18;
    u8 facing4, facing8, angle;
    u8 pad1C[0x20 - 0x1C];
    struct Sub sub20;
    u8 pad30[0x54 - 0x30];
    struct Vec target;
    u8 pad5C[0x65 - 0x5C];
    u8 motionAngle;
    u8 pad66[2];
    struct Vec pos;
    u8 pad70[0xE0 - 0x70];
    struct Display display;
    u8 padF0[0x168 - 0xF0];
    Entry entry;
    u8 pad1A0[0x1CC - 0x168 - sizeof(Entry)];
    u8 paletteBuf[0x208 - 0x1CC];
    s32 speed;
    s32 speed2;
};

extern u8 *gSceneEventDispatchState;

void SceneMessages_SetPendingTrigger(void *, void *);
s32 Math_Atan2(s32, s32);
void SceneNpc_PlayAttachmentEffect(struct SceneNpc *, s32);
void Actor_SetAttachmentEffect(struct SceneNpc *, s32, s32, s32);
void sub_081D010C(struct SceneNpc *, struct Message *);
void CpuSet(const void *, void *, u32);

static inline void setPalette(struct Display *display, u8 *palette)
{
    display->palette = palette;
}

static inline void copyPalette(struct SceneNpc *npc, u8 *source)
{
    u8 *destination = npc->paletteBuf;
    CpuSet(source, destination, 0x04000008);
    setPalette(&npc->display, destination);
}

static inline void setFlags(struct SceneNpc *npc, s32 mask)
{
    npc->flags = mask | npc->flags;
}
static inline void clearFlags(struct SceneNpc *npc, s32 mask)
{
    mask = ~mask;
    npc->flags = mask & npc->flags;
}

static inline void setState(struct SceneNpc *npc, u32 sub)
{
    npc->state = 0;
    npc->entered = 0;
    npc->sub = sub;
    npc->timer = 0;
}

static inline void setFacing(struct SceneNpc *npc, u32 a)
{
    u16 angle;
    npc->motionAngle = a;
    angle = a;
    {
        s32 facing = (angle + 0x70) >> 5;
        u32 mask = 7;
        mask &= facing;
        npc->facing8 = mask;
    }
    {
        s32 facing = (angle + 0x60) >> 6;
        u32 mask = 3;
        mask &= facing;
        npc->facing4 = mask;
    }
}

static inline void aim(struct SceneNpc *npc, struct Message *m)
{
    struct Vec *t, *p;
    npc->target.x = m->params[0];
    npc->target.y = m->params[1];
    npc->target.z = m->params[2];
    t = &npc->target;
    p = &npc->pos;
    npc->angle = Math_Atan2(t->x - p->x, t->z - p->z);
}

static inline void setSpeed(struct SceneNpc *npc, s32 speed)
{
    npc->speed = speed;
    npc->speed2 = speed * speed;
}

void SceneNpc_DispatchCommands(struct SceneNpc *npc)
{
    Entry *entry = &npc->entry;
    struct Sub *sub = &npc->sub20;
    s32 i;
    i = 0;
    if (i < entry->count[gSceneEventDispatchState[0x24]])
        do {
            struct Message *m;
            u8 *controller = gSceneEventDispatchState;
            m = entry->messages[controller[0x24]][i];
            SceneMessages_SetPendingTrigger(entry, m);
            switch (m->command) {
                case 0:
                    if (sub->flag) {
                        setState(npc, 0x22);
                        npc->changed = 1;
                    } else {
                        setState(npc, 0);
                        npc->changed = 1;
                    }
                    break;

                case 1:
                    setFacing(npc, (u8)((m->params[0] + 5) << 5));
                    if (sub->flag) {
                        setState(npc, 0x23);
                        npc->changed = 1;
                    } else {
                        setState(npc, 1);
                        npc->changed = 1;
                    }
                    break;

                case 36:
                    aim(npc, m);
                    setSpeed(npc, 10);
                    setState(npc, 2);
                    npc->changed = 1;
                    break;

                case 4:
                    aim(npc, m);
                    setSpeed(npc, 10);
                    setState(npc, 0x15);
                    npc->changed = 1;
                    break;

                case 5:
                    aim(npc, m);
                    setSpeed(npc, 20);
                    setState(npc, 0x15);
                    npc->changed = 1;
                    break;

                case 3:
                    npc->angle = (m->params[0] + 5) << 5;
                    setState(npc, 3);
                    npc->changed = 1;
                    break;

                case 6:
                    setState(npc, 4);
                    npc->changed = 1;
                    break;

                case 7:
                    setState(npc, 5);
                    npc->changed = 1;
                    break;

                case 8: {
                    register u32 directionMask asm("r5");
                    npc->angle = (m->params[0] + 5) << 5;
                    {
                        register u32 flags asm("r0") = m->flags;
                        register u32 mask asm("r2");
                        directionMask = 3;
                        mask = 3;
                        mask &= flags;
                        setFlags(npc, mask);
                    }
                    if (m->flags & 1)
                        setFlags(npc, 1);
                    {
                        register u32 storedAngle asm("r2") = npc->angle;
                        s16 angle;
                        npc->motionAngle = storedAngle;
                        angle = storedAngle;
                        {
                            s32 facing = (angle + 0x70) >> 5;
                            register u32 mask asm("r0");
                            mask = 7;
                            mask &= facing;
                            npc->facing8 = mask;
                        }
                        {
                            s32 facing = (angle + 0x60) >> 6;
                            register u32 mask asm("r0") = directionMask;
                            mask &= facing;
                            npc->facing4 = mask;
                        }
                    }
                    setState(npc, 0x10);
                    npc->changed = 1;
                    break;
                }

                case 9: {
                    register u16 flags asm("r1") = m->flags;
                    u16 mask = flags;
                    mask &= 2;
                    setFlags(npc, mask);
                }
                    setState(npc, 0x11);
                    npc->changed = 1;
                    break;

                case 10:
                    setState(npc, 0x13);
                    npc->changed = 1;
                    break;

                case 25:
                    if (sub->flag)
                        SceneNpc_PlayAttachmentEffect(npc, m->params[0]);
                    else
                        Actor_SetAttachmentEffect(npc, m->params[0], 0xB4, 0xB4);
                    break;

                case 11:
                    setState(npc, 0x14);
                    npc->changed = 1;
                    break;

                case 12:
                    setState(npc, 0x1E);
                    npc->changed = 1;
                    break;

                case 65:
                    setState(npc, 0x1F);
                    npc->changed = 1;
                    break;

                case 66:
                    setState(npc, 0x20);
                    npc->changed = 1;
                    break;

                case 67:
                    setState(npc, 0x21);
                    npc->changed = 1;
                    break;

                case 13:
                    setFlags(npc, 4);
                    copyPalette(npc, gPaletteBankData + 0x2B00);
                    break;

                case 14:
                    clearFlags(npc, 4);
                    copyPalette(npc, gPaletteBankData + 0x2B60);
                    break;

                case 16:
                    clearFlags(npc, 4);
                    copyPalette(npc, gPaletteBankData + 0x2AE0);
                    break;

                case 15:
                    setFlags(npc, 4);
                    npc->sub20.h2E = 0;
                    copyPalette(npc, gPaletteBankData + 0x2AE0);
                    break;

                case 64:
                    npc->pos.x = m->params[0];
                    npc->pos.y = m->params[1];
                    npc->pos.z = m->params[2];
                    break;

                case 17:
                    npc->angle = (m->params[0] + 5) << 5;
                    setFacing(npc, (npc->angle + 0x80) & 255);
                    setSpeed(npc, m->params[1]);
                    setState(npc, 0x17);
                    npc->changed = 1;
                    break;

                case 18:
                    npc->angle = (m->params[0] + 5) << 5;
                    setFacing(npc, (npc->angle + 0x80) & 255);
                    setSpeed(npc, m->params[1]);
                    setState(npc, 0x18);
                    npc->changed = 1;
                    break;

                case 19:
                    setFacing(npc, (u8)((m->params[0] + 5) << 5));
                    setState(npc, 0x19);
                    npc->changed = 1;
                    break;

                case 20:
                    setState(npc, 0x1A);
                    npc->changed = 1;
                    break;

                case 21:
                    setState(npc, 0x1B);
                    npc->changed = 1;
                    break;

                case 22:
                    setState(npc, 0x1C);
                    npc->changed = 1;
                    break;

                case 23:
                    setFacing(npc, (u8)((m->params[0] + 5) << 5));
                    setState(npc, 0x1D);
                    npc->changed = 1;
                    break;

                case 24:
                    sub_081D010C(npc, m);
                    break;
            }

            i++;
        } while (i < entry->count[gSceneEventDispatchState[0x24]]);
}
