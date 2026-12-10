#include "global.h"
#include "link/selection/link_selection_mode.h"
#include "scene/areas/area_effect_link.h"
s32 ByteSequence_AdvanceEncodedValue(struct AreaEffectLinkState *session, const u8 *bytes,
                                     s32 count)
{
    if (session->sendByteIndex < count) {
        u32 value;
        if (session->sendResult < 0)
            return 0;
        value = bytes[session->sendByteIndex] | ((session->sendByteIndex & 3) << 8);
        value |= LINK_SELECTION_BYTE;
        session->requestedMode = value;
        session->sendByteIndex++;
        if (session->sendByteIndex < count)
            return 0;
    }
    return 1;
}
