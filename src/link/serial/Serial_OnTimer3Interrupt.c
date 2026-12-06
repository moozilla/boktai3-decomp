#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
#include "link/serial/serial.h"
// Timer 3 handler installed by Serial_EnableTimer3Polling: exchanges multiplayer words and moves bytes through the receive and send rings

/* Timer 3 handler for the multiplayer serial link: reads the three peer
   words, queues received data and sends the next queued byte. */
void Serial_OnTimer3Interrupt(void)
{
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u16 word = REG_SIOMULTI1;
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u32 word2 = REG_SIOMULTI2;
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    u32 word3 = REG_SIOMULTI3;
    u32 send = 0;
    gSerialMultiplayer1Word = word;
    if ((REG_SIOCNT & (SIO_START | SIO_ERROR)) || word2 != SERIAL_NO_WORD || word3 != word2) {
        if (word2 != SERIAL_NO_WORD || word3 != word2)
            gSerialTransferStatus = SERIAL_ERROR_EXTRA_PEER;
        else
            gSerialTransferStatus = SERIAL_ERROR_HARDWARE;
    } else {
        if ((word & SERIAL_WORD_DATA) && word != word3) {
            gSerialByteReceiveBuffer[gSerialByteReceiveWrite] = word;
            gSerialByteReceiveWrite = (gSerialByteReceiveWrite + 1) & 0x3F;
            gSerialByteReceiveCount++;
        }
        if (gSerialByteReceiveCount > 0x3E)
            send |= SERIAL_WORD_FULL;
        if (gSerialByteSendCount > 0 && !(word & SERIAL_WORD_FULL)) {
            send |= gSerialByteSendBuffer[gSerialByteSendRead];
            gSerialByteSendRead = (gSerialByteSendRead + 1) & 0x3F;
            gSerialByteSendCount--;
            send |= SERIAL_WORD_DATA;
        }
        if (send == SERIAL_NO_WORD)
            send = SERIAL_WORD_IDLE;
        REG_SIOMLT_SEND = send;
    }
    REG_SIOCNT |= SIO_START;
    REG_TM3CNT_L = 0xF5D8;
    gSerialPeer1Interrupts++;
}
