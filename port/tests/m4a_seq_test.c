/* Host test of the port's MP2K command handlers (port/game/m4a_seq.c) against
 * the ROM's m4a_1.s: ply_lfos and ply_mod clear the modulation through the
 * sequencer's own routine (ROM 0822FD64), never the C ClearModM, and ply_modt
 * (ROM 0822F7DC) only sets the type and marks volume and pitch. */
#include "global.h"
#include "gba/m4a_internal.h"

void ply_lfos(struct MusicPlayerInfo *, struct MusicPlayerTrack *);
void ply_mod(struct MusicPlayerInfo *, struct MusicPlayerTrack *);
void ply_modt(struct MusicPlayerInfo *, struct MusicPlayerTrack *);

static int clear_mod_m_calls;
void ClearModM(struct MusicPlayerTrack *track) { (void)track; clear_mod_m_calls++; }

static void prime(struct MusicPlayerTrack *t, u8 *cmd, u8 modT)
{
    u8 *p = (u8 *)t;
    unsigned i;
    for (i = 0; i < sizeof(*t); i++) p[i] = 0;
    t->cmdPtr = cmd;
    t->modT = modT;
    t->modM = 40;
    t->lfoSpeedC = 7;
    t->flags = 0x80;
}

int m4a_seq_test_run(void)
{
    struct MusicPlayerTrack t;
    u8 zero[1] = {0}, five[1] = {5}, one[1] = {1};
    prime(&t, zero, 0);
    ply_lfos(0, &t);
    if (t.lfoSpeed != 0 || t.modM != 0 || t.lfoSpeedC != 0 || t.flags != (0x80 | MPT_FLG_PITCHG)) return 1;
    prime(&t, zero, 1);
    ply_mod(0, &t);
    if (t.mod != 0 || t.modM != 0 || t.lfoSpeedC != 0 || t.flags != (0x80 | MPT_FLG_VOLCHG)) return 2;
    prime(&t, five, 0);
    ply_mod(0, &t);
    if (t.mod != 5 || t.modM != 40 || t.lfoSpeedC != 7 || t.flags != 0x80) return 3;
    /* ply_modt with a new type: the modulation keeps running, both flags set. */
    prime(&t, one, 0);
    ply_modt(0, &t);
    if (t.modT != 1 || t.modM != 40 || t.lfoSpeedC != 7 || t.flags != (0x80 | MPT_FLG_VOLCHG | MPT_FLG_PITCHG)) return 4;
    /* The same type again: nothing changes but the command pointer. */
    prime(&t, one, 1);
    ply_modt(0, &t);
    if (t.modT != 1 || t.modM != 40 || t.flags != 0x80 || t.cmdPtr != one + 1) return 5;
    if (clear_mod_m_calls) return 6;
    return 0;
}

int main(void) { return m4a_seq_test_run(); }
