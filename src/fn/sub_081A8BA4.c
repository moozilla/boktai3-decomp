#define ActorSoundPhase_StopSong Vanargand_StopActionSequence
#include "global.h"
struct ActorSoundPhase {
    u8 f0[0xAA];
    u8 st;
    u8 previousPhase;
    u8 g[3];
    u8 af;
    u8 b0;
    u8 f2[0xC4 - 0xB1];
    u32 c4;
    u8 pad[0xf38 - 0xc8];
    s32 attachment;
};
void Vanargand_StopActionSequence(void *);
void Player_AddExperience(s32);
void ScenePanel_ApplyPairTransition(void *);
static inline u8 chk(struct ActorSoundPhase *p)
{
    u8 *q = &p->b0;
    if (*q != 0) {
        *q = 0;
        *(q - 1) = 0;
        return TRUE;
    }
    return FALSE;
}
void ActorSoundPhase_EnterPhase21(struct ActorSoundPhase *p)
{
    struct ActorSoundPhase *q = p;
    if (chk(p)) {
        if (p->previousPhase != 21) {
            u32 v = 21;
            Vanargand_StopActionSequence((u8 *)p + 0x21c);
            p->st = v;
        }
        Player_AddExperience(q->attachment);
    }
    p->c4++;
}
