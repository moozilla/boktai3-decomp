/* Probe the inclusive upper palette key, adjacent misses and the actual
 * threshold comparisons made by the stock UI and sun clock code. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

void Run(void)
{
    u32 (*lookup)(u16) = (void *)0x08227939;
    u8 (*highlight)(int) = (void *)0x082282A5;
    u16 (*upper)(u32) = (void *)0x0822C291;
    u16 (*lower)(u32) = (void *)0x0822C2A1;
    const u16 *pairs = (const u16 *)0x08E87B78;
    volatile u16 *out = (volatile u16 *)0x02002000;
    unsigned i;

    for (i = 0; i < 183; i++) {
        *out++ = lookup(pairs[i * 2]);
        *out++ = lookup(pairs[i * 2] + 1);
    }
    for (i = 0; i < 64; i++)
        *out++ = highlight(i);
    for (i = 0; i < 11; i++) {
        *out++ = lower(i);
        *out++ = upper(i);
    }
    *out++ = 0xBEEF;
    for (;;) {
    }
}
