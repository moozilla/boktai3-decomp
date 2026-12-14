#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void Sound_StopSong(u32);
void Ratatosk_BeginInterruptState(struct Ratatosk *p)
{
    p->savedCounter = p->actionCounter;
    p->savedFrame = p->callbackFrame;
    p->savedAttack = p->actionPhase;
    p->savedSequence = p->sequence;
    Ratatosk_EnterPhase(p, RATATOSK_ATTACK_SUN_ORB_RELOCATION);
    Sound_StopSong(0x570);
}
