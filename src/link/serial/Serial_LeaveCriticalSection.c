#include "global.h"
#include "gba/io_reg.h"
// Sets IME again after byte-stream ring buffer access

void Serial_LeaveCriticalSection(void)
{
    REG_IME = 1;
}
