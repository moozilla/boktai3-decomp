#include "platform.h"
#include "devices.h"
#include "ppu.h"

static Ppu ppu;
static PpuMemory memory;
static uint16_t framebuffer[PPU_WIDTH * PPU_HEIGHT];
static uint32_t capture_frame[PPU_WIDTH * PPU_HEIGHT];
static int render_enabled = 1;
static int present_rgb888;
static void render(void *context, unsigned line)
{
    (void)context;
    if (!render_enabled) return;
    if (line == 0) ppu_begin_frame(&ppu, &memory);
    if (present_rgb888)
        ppu_render_scanline_rgb888(&ppu, &memory, line, capture_frame + line * PPU_WIDTH);
    else
        ppu_render_scanline(&ppu, &memory, line, framebuffer + line * PPU_WIDTH);
}
static void write_register(void *context, unsigned offset, unsigned width)
{
    (void)context;
    ppu_write_register(&ppu, &memory, offset, width);
}
int port_video_init(void)
{
    memory.io = port_memory_pointer(PORT_IO_BASE, PORT_IO_SIZE);
    memory.palette = port_memory_pointer(PORT_PALETTE_BASE, PORT_PALETTE_SIZE);
    memory.vram = port_memory_pointer(PORT_VRAM_BASE, PORT_VRAM_SIZE);
    memory.oam = port_memory_pointer(PORT_OAM_BASE, PORT_OAM_SIZE);
    if (!memory.io || !memory.palette || !memory.vram || !memory.oam) return -1;
    port_devices_set_renderer(render, write_register, NULL);
    return 0;
}
const uint16_t *port_video_framebuffer(void) { return framebuffer; }
/* Headless hosts that never look at the screen skip the PPU (most of a frame's
 * cost); the game never reads the framebuffer, so its state is unchanged. */
void port_video_set_enabled(int enabled) { render_enabled = enabled != 0; }

/* Opt into the mGBA screenshot renderer while the game runs. This selects
 * the host surface to fill, without adding a second render pass. The frame
 * import still receives the RGB555 buffer, which is idle in this mode.
 * A live game and the capture-line test never run at the same time. */
const uint32_t *port_video_set_rgb888(int enabled)
{
    present_rgb888 = enabled != 0;
    return capture_frame;
}

/* Replay a captured line through the same C renderer. The caller supplies
 * hardware banks at their normal addresses and the captured affine latches. */
int port_video_capture_line(unsigned line, int32_t x2, int32_t y2, int32_t x3, int32_t y3)
{
    if (line >= PPU_HEIGHT || !memory.io) return -1;
    if (line == 0) ppu_begin_frame(&ppu, &memory);
    ppu.affine_x[0] = x2; ppu.affine_y[0] = y2;
    ppu.affine_x[1] = x3; ppu.affine_y[1] = y3;
    ppu_render_scanline_rgb888(&ppu, &memory, line, capture_frame + line * PPU_WIDTH);
    return 0;
}
const uint32_t *port_video_capture_framebuffer(void) { return capture_frame; }
