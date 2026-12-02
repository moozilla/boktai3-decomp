/* Compare software writes to DISPSTAT on a stationary scanline. */
#include "hw.h"
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <stdio.h>

enum {
    DISPSTAT = 0x04000004,
    VCOUNT = 0x04000006,
    INTERRUPT_FLAGS = 0x04000202,
    COMPARE_MATCH = 4,
    COMPARE_IRQ_ENABLE = 0x20,
};

static void quiet_log(struct mLogger *logger, int category, enum mLogLevel level,
                     const char *format, va_list args)
{
    (void)logger;
    (void)category;
    if (level & (mLOG_FATAL | mLOG_ERROR)) vfprintf(stderr, format, args);
}

int main(int argc, char **argv)
{
    static Hw hw;
    static struct mLogger logger = {quiet_log, NULL};
    struct mCore *core;
    unsigned i, line;
    uint16_t match, mismatch, writes[5];
    if (argc != 2) return 2;
    mLogSetDefaultLogger(&logger);
    core = mCoreFind(argv[1]);
    if (!core || !core->init(core)) return 2;
    mCoreInitConfig(core, NULL);
    if (!mCoreLoadFile(core, argv[1])) {
        core->deinit(core);
        return 2;
    }
    core->rtc.override = RTC_FIXED;
    core->rtc.value = INT64_C(1132315200000);
    core->reset(core);
    core->runFrame(core);
    line = core->busRead16(core, VCOUNT);
    hw_init(&hw, NULL);
    hw_scanline_start(&hw, line);
    match = (uint16_t)(line << 8 | COMPARE_IRQ_ENABLE);
    mismatch = (uint16_t)(((line + 1) % 228) << 8 | COMPARE_IRQ_ENABLE);
    writes[0] = mismatch;
    writes[1] = match;
    writes[2] = match | 7;
    writes[3] = mismatch | 7;
    writes[4] = match;
    printf("line=%u\n", line);
    for (i = 0; i < sizeof(writes) / sizeof(*writes); ++i) {
        core->busWrite16(core, INTERRUPT_FLAGS, 0xffff);
        hw_write16(&hw, INTERRUPT_FLAGS, 0xffff);
        core->busWrite16(core, DISPSTAT, writes[i]);
        hw_write16(&hw, DISPSTAT, writes[i]);
        printf("%u %u %u %u\n",
               !!(core->busRead16(core, DISPSTAT) & COMPARE_MATCH),
               !!(hw_read16(&hw, DISPSTAT) & COMPARE_MATCH),
               !!(core->busRead16(core, INTERRUPT_FLAGS) & COMPARE_MATCH),
               !!(hw_read16(&hw, INTERRUPT_FLAGS) & COMPARE_MATCH));
    }
    core->deinit(core);
    return 0;
}
