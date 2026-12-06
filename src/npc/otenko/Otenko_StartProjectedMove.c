#include "npc/otenko/otenko_actor.h"
#include "engine/math/math_shift.h"
// Command handler from Otenko_DispatchCommands: saves position; sets target and dash duration from the message; picks the heading and enters state 0x24

struct Msg081D010C {
    u8 pad[8];
    s16 x, y, z;
    s16 w;
    u16 dir;
};

void Otenko_UpdateProjectedMove(void);

void Otenko_StartProjectedMove(struct OtenkoActor *npc, struct Msg081D010C *m)
{
    struct ContactPosition *t;
    struct OtenkoEffectState *effect = &npc->effect;
    u32 ang;
    s32 zero, k;
    void (*cb)(void);
    npc->savedPosition = *(const struct ContactPosition *)npc->display.position;
    npc->savedPosition.y = Math_ShiftTowardZero(npc->projection.height, 12);
    {
        s32 x = m->x, y = m->y, z = m->z;
        t = &npc->target;
        t->x = x;
        t->y = y;
        t->z = z;
    }
    effect->dashDuration = m->w;
    if (m->dir <= 7)
        ang = ((m->dir << 29) + 0xA0000000) >> 24;
    else {
        struct ContactPosition *p = &npc->savedPosition;
        ang = Math_Atan2(t->x - p->x, t->z - p->z);
    }
    npc->targetAngle = ang;
    k = 0x24;
    zero = 0;
    npc->stage = 0;
    do {
        npc->stageEntered = 0;
    } while (0);
    npc->state = k;
    npc->timer = 0;
    npc->commandEntered = 1;
    cb = Otenko_UpdateProjectedMove;
    npc->prevState = 0x21;
    npc->stateCallback = cb;
    npc->stateFrame = 0;
    npc->animationEntered = 1;
    npc->animationPhase = zero;
}
