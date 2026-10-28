#include "global.h"
#include "named_object.h"

extern u8 *gUnk_02000580[];
u8 *NamedObject_GetFollowTarget(void);
void Player_ClearAttachmentFlags(u8 *, s32);
static inline void clearBits(s16 *p, s32 mask)
{
    *p &= mask;
}
/* Script: undoes a named object's follow (-f in NamedObject_CreateFromScript):
   clears the manager's +0x1370, resets the player's +0x40, Player_ClearAttachmentFlags and
   clears the follow flags (tentative). */
void NamedObject_ReleaseFromScript(void)
{
    u8 *manager = gNamedObjectManager;
    u8 *e = NamedObject_GetFollowTarget();
    *(u32 *)(manager + 0x1370) = 0;
    {
        u8 *player = gUnk_02000580[0];
        *(u8 **)(player + 0x40) = player + 0x284;
        Player_ClearAttachmentFlags(player, 1);
    }
    clearBits((s16 *)(e + 0xB8), ~8);
    gUnk_02000580[0][0x701] &= 0xFE;
}
