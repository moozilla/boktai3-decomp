#include "global.h"
#include "gba/io_reg.h"
// Clears IME around byte-stream ring buffer access in the message receive and send routines

void Serial_EnterCriticalSection(void)
{
    REG_IME = 0;
}
