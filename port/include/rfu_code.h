#ifndef BOKTAI_RFU_CODE_H
#define BOKTAI_RFU_CODE_H

#include <stdint.h>

/* rfu_initializeAPI installs two copies in the game's gRfuApiBuffer
 * workspace. Translate the copied instruction's address to its source. */
static inline uint32_t rfu_copied_rom_pc(uint32_t address)
{
    if (address - 0x03001c0cu < 0x960u)
        return address - 0x03001c0cu + 0x08244a38u; /* IntrSIO32 */
    if (address - 0x0300181cu < 0x30u)
        return address - 0x0300181cu + 0x0824690cu; /* rfu_STC_fastCopy */
    return 0;
}

#endif
