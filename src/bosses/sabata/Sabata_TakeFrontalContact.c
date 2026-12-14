#include "global.h"
#include "bosses/sabata/sabata.h"

/* Consume the frontal-contact flag: 1 if the player touched his front since the last call. */
s32 Sabata_TakeFrontalContact(struct Sabata *sabata)
{
    s32 taken;
    if (sabata->frontalContact == 0) {
        taken = 0;
    } else {
        sabata->frontalContact = 0;
        taken = 1;
    }
    return taken;
}
