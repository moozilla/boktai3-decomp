#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
#include "link/serial/serial.h"

/* Serial interrupt handler for the multiplayer link: reads the peer words,
   queues received data, sends the next queued byte and latches the role. */
void sub_082227D8(void)
{
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u16 a = REG_SIOMULTI0;
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u32 b = REG_SIOMULTI2;
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u32 c = REG_SIOMULTI3;
    u32 send = 0;
    gSerialMultiplayer0Word = a;
    if ((REG_SIOCNT & 0x40) || b != 0xFFFF || c != b) {
        if (b != 0xFFFF || c != b)
            gSerialTransferStatus = -7;
        else
            gSerialTransferStatus = -8;
    } else {
        if ((a & 0x2000) && a != c) {
            gSerialByteReceiveBuffer[gSerialByteReceiveWrite] = a;
            gSerialByteReceiveWrite = (gSerialByteReceiveWrite + 1) & 0x3F;
            gSerialByteReceiveCount++;
        }
        if (gSerialByteReceiveCount > 0x3E)
            send |= 0x4000;
        if (gSerialByteSendCount > 0 && !(a & 0x4000)) {
            send |= gSerialByteSendBuffer[gSerialByteSendRead];
            gSerialByteSendRead = (gSerialByteSendRead + 1) & 0x3F;
            gSerialByteSendCount--;
            send |= 0x2000;
        }
        if (send == 0xFFFF)
            send = 0x8000;
        REG_SIOMLT_SEND = send;
        if (gSerialConnectionRole == -1) {
            gSerialConnectionRole = (REG_SIOCNT >> 4) & 3;
            if (gSerialConnectionRole != 1)
                gSerialTransferStatus = -5;
        }
    }
    gSerialPeer0Interrupts++;
}
