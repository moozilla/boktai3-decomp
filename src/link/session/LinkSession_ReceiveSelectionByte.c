#include "global.h"
#include "scene/areas/area_effect_link.h"
#include "link/selection/link_selection_mode.h"
static inline u8 IsByte(u16 word)
{
    if ((word & LINK_SELECTION_MODE_MASK) == LINK_SELECTION_BYTE)
        return 1;
    return 0;
}
static inline u16 LinkSession_GetWord(struct AreaEffectLinkState *session, s32 player)
{
    if (player < 0)
        return 0xFFFF;
    return session->selection[player];
}
s32 LinkSession_ReceiveSelectionByte(struct AreaEffectLinkState *session, u8 *destination,
                                     s32 player, s32 length)
{
    u32 word;
    u8 *out;
    if (session->receivedByteCounts[player] >= length)
        return 1;
    out = destination + session->receivedByteCounts[player];
    word = LinkSession_GetWord(session, player);
    if (IsByte(word)) {
        u32 sequence = word & LINK_SELECTION_SEQUENCE;
        u32 count = session->receivedByteCounts[player];
        u32 mask = 3;
        sequence >>= 8;
        if (sequence == (mask & count)) {
            *out = word;
            session->receivedByteCounts[player] = count + 1;
            if (session->receivedByteCounts[player] >= length)
                return 1;
        }
    }
    return 0;
}
