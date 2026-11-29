#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
#include "link/serial/serial.h"

/* Timer 3 handler for the multiplayer serial link: reads the three peer
   words, queues received data and sends the next queued byte. */
void sub_082225FC(void)
{
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u16 a = REG_SIOMULTI1;
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u32 b = REG_SIOMULTI2;
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u32 c = REG_SIOMULTI3;
    u32 send = 0;
    gSerialMultiplayer1Word = a;
    if ((REG_SIOCNT & 0xC0) || b != 0xFFFF || c != b) {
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
    }
    REG_SIOCNT |= 0x80;
    REG_TM3CNT_L = 0xF5D8;
    gSerialPeer1Interrupts++;
}
