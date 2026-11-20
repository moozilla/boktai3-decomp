// Two independent GBA cores. All guest addresses come from game.h, generated
// from the game's symbols and ARM struct layouts by play.py.
#include <mgba/core/config.h>
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/interface.h>
#include <mgba/internal/arm/arm.h>
#include <mgba-util/vfs.h>

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

enum { WIDTH = 240, HEIGHT = 160, ROOM = 2789, GHOUL_ID = 0xC871, GHOUL_CATEGORY = 4 };
enum { A = 1, B = 2, START = 8, RIGHT = 16, LEFT = 32, UP = 64, DOWN = 128 };
enum { SENSOR_DARK = 232, SENSOR_BRIGHT = 20, SOLAR_EXPOSURE = 2 };

struct Position {
    int16_t x, y, z, pad;
};

struct World {
    struct mCore *core;
    struct ARMCore *cpu;
    struct GBALuminanceSource sensor;
    mColor pixels[WIDTH * HEIGHT];
    uint8_t reading;
    uint32_t scratch, projectiles;
    const char *name;
};

static void fail(const char *message)
{
    fprintf(stderr, "sunheist: %s\n", message);
    exit(EXIT_FAILURE);
}

static uint8_t read_light(struct GBALuminanceSource *sensor)
{
    return ((struct World *)((char *)sensor - offsetof(struct World, sensor)))->reading;
}

static void sample_light(struct GBALuminanceSource *sensor)
{
    (void)sensor;
}

static void log_mgba(struct mLogger *logger, int category, enum mLogLevel level,
                     const char *message, va_list arguments)
{
    (void)logger;
    (void)category;
    if (level & (mLOG_ERROR | mLOG_FATAL)) {
        vfprintf(stderr, message, arguments);
        fputc('\n', stderr);
    }
}

static struct mLogger logger = { .log = log_mgba };

static uint32_t read32(struct World *world, uint32_t address)
{
    return world->core->rawRead32(world->core, address, -1);
}

static uint16_t read16(struct World *world, uint32_t address)
{
    return world->core->rawRead16(world->core, address, -1);
}

static uint8_t read8(struct World *world, uint32_t address)
{
    return world->core->rawRead8(world->core, address, -1);
}

static void write32(struct World *world, uint32_t address, uint32_t value)
{
    world->core->rawWrite32(world->core, address, -1, value);
}

static void write16(struct World *world, uint32_t address, uint16_t value)
{
    world->core->rawWrite16(world->core, address, -1, value);
}

static void write8(struct World *world, uint32_t address, uint8_t value)
{
    world->core->rawWrite8(world->core, address, -1, value);
}

static struct Position read_position(struct World *world, uint32_t address)
{
    return (struct Position){ read16(world, address), read16(world, address + 2),
                              read16(world, address + 4), read16(world, address + 6) };
}

static void write_position(struct World *world, uint32_t address, struct Position pos)
{
    write16(world, address, pos.x);
    write16(world, address + 2, pos.y);
    write16(world, address + 4, pos.z);
    write16(world, address + 6, pos.pad);
}

static bool is_ram(uint32_t address)
{
    return address >= 0x02000000 && address < 0x02040000 && !(address & 3);
}

static uint32_t next_instruction(struct World *world)
{
    struct ARMCore *cpu = world->cpu;
    return cpu->gprs[ARM_PC] - (cpu->executionMode == MODE_THUMB ? 2 : 4);
}

static void seek_scheduler(struct World *world)
{
    struct ARMCore *cpu = world->cpu;
    for (unsigned i = 0; i < 500000; ++i) {
        while (cpu->cycles >= cpu->nextEvent)
            cpu->irqh.processEvents(cpu);
        if (cpu->executionMode == MODE_THUMB && next_instruction(world) == TaskSystem_RunFrame)
            return;
        world->core->step(world->core);
    }
    fprintf(stderr, "%s scheduler timeout at %08x\n", world->name, next_instruction(world));
    fail("could not reach the game's scheduler");
}

// Enter a real Thumb function between scheduler ticks. Use the scheduler's
// untouched entry as its return address, then restore the interrupted caller.
static uint32_t invoke(struct World *world, uint32_t function, const uint32_t *args, size_t n)
{
    struct ARMCore *cpu = world->cpu;
    seek_scheduler(world);
    int32_t registers[ARM_PC];
    memcpy(registers, cpu->gprs, sizeof(registers));
    uint32_t flags = cpu->cpsr.packed;
    uint32_t sp = registers[ARM_SP];
    const size_t stack_args = n > 4 ? n - 4 : 0;
    sp -= (stack_args + (stack_args & 1)) * 4;
    for (size_t i = 0; i < n && i < 4; ++i)
        cpu->gprs[i] = args[i];
    for (size_t i = 0; i < stack_args; ++i)
        write32(world, sp + i * 4, args[i + 4]);
    cpu->gprs[ARM_SP] = sp;
    cpu->gprs[ARM_LR] = TaskSystem_RunFrame | 1u;
    world->core->writeRegister(world->core, "pc", function);
    seek_scheduler(world);
    uint32_t result = cpu->gprs[0];
    memcpy(cpu->gprs, registers, sizeof(registers));
    cpu->cpsr.packed = flags;
    return result;
}

#define CALL(world, fn, ...) \
    invoke(world, fn, (const uint32_t[]){ __VA_ARGS__ }, \
           sizeof((const uint32_t[]){ __VA_ARGS__ }) / sizeof(uint32_t))

static void frames(struct World *world, unsigned n, unsigned keys)
{
    world->core->setKeys(world->core, keys);
    for (unsigned i = 0; i < n; ++i)
        world->core->runFrame(world->core);
    world->core->setKeys(world->core, 0);
}

static uint32_t game(struct World *world)
{
    return read32(world, gGameState);
}

static uint32_t player(struct World *world)
{
    return read32(world, gPlayers);
}

static int sunlight(struct World *world)
{
    return read16(world, game(world) + Game_solar);
}

static void script(struct World *world, unsigned proc, const uint32_t *args, size_t count)
{
    uint32_t arg = world->scratch;
    write32(world, arg, count);
    write32(world, arg + 4, arg + 8);
    for (size_t i = 0; i < count; ++i)
        write32(world, arg + 8 + i * 4, args[i]);
    CALL(world, Script_Call, proc, count ? arg : 0);
}

static void start_world(struct World *world, const char *rom, const char *save, const char *name)
{
    world->name = name;
    world->reading = SENSOR_DARK;
    world->sensor = (struct GBALuminanceSource){ sample_light, read_light };
    world->core = mCoreFind(rom);
    if (!world->core || !world->core->init(world->core))
        fail("could not initialize mGBA");
    struct mCore *core = world->core;
    struct VFile *cart = VFileOpen(rom, O_RDONLY);
    if (!cart || !core->loadROM(core, cart))
        fail("could not load ROM");
    mCoreInitConfig(core, NULL);
    core->setVideoBuffer(core, world->pixels, WIDTH);
    core->setPeripheral(core, mPERIPH_GBA_LUMINANCE, &world->sensor);
    core->rtc.override = RTC_FIXED;
    core->rtc.value = 1128150000000LL;
    FILE *input = fopen(save, "rb");
    uint8_t battery[8192];
    if (!input || fread(battery, 1, sizeof(battery), input) != sizeof(battery))
        fail("could not read the checkpoint");
    fclose(input);
    if (!core->loadSave(core, VFileMemChunk(battery, sizeof(battery))))
        fail("could not load the checkpoint");
    core->reset(core);
    world->cpu = core->cpu;

    // The same title / Continue input verified by tests/solar_sensor.txt.
    static const struct { unsigned frames, keys; } boot[] = {
        {300, 0}, {2, START}, {68, 0}, {2, A}, {158, 0}, {2, START}, {128, 0},
        {2, A}, {128, 0}, {2, START}, {308, 0}, {2, START}, {128, 0},
        {2, START}, {128, 0}, {2, A}, {158, 0}, {2, A}, {308, 0},
    };
    for (size_t i = 0; i < sizeof(boot) / sizeof(boot[0]); ++i)
        frames(world, boot[i].frames, boot[i].keys);
    if (!is_ram(player(world)))
        fail("Continue did not load a player");
    world->scratch = CALL(world, Heap_Alloc, 256);
    if (!is_ram(world->scratch))
        fail("could not reserve guest call parameters");
    static const uint32_t destination[] = { ROOM, 7, 0 };
    script(world, 945, destination, 3);
    frames(world, 240, 0);
    if (read32(world, game(world) + Game_scene) != ROOM)
        fail("could not enter Sealed Prison");
    if (!CALL(world, Solar_CaptureBaseline))
        fail("solar cartridge calibration has not settled");
    world->projectiles = CALL(world, Task4E01_GetOrCreate);
    if (!is_ram(world->projectiles))
        fail("could not create projectile manager");
}

static uint32_t find_ghoul(struct World *world)
{
    uint32_t node = read32(world, gSceneActorRegistryNode);
    for (unsigned i = 0; i < 64 && is_ram(node); ++i) {
        uint32_t actor = read32(world, node + Node_actor);
        if (is_ram(actor) && read8(world, actor + Actor_category) == GHOUL_CATEGORY &&
            (uint16_t)read32(world, actor + Actor_id) == GHOUL_ID)
            return actor;
        node = read32(world, node + Node_next);
    }
    return 0;
}

struct Bolt {
    uint8_t heading;
    uint16_t lifetime;
    int32_t speed;
    uint32_t damage[5];
};

static int32_t launch(struct World *world, struct Position origin, const struct Bolt *bolt)
{
    uint32_t config = world->scratch;
    uint32_t position = config + Projectile_size;
    write_position(world, position, origin);
    CALL(world, Projectile_InitializeParams, config);
    CALL(world, Projectile_SetFlightParams, config, 0, bolt->lifetime, bolt->heading, bolt->speed);
    CALL(world, Projectile_SetDamageParams, config, bolt->damage[0], bolt->damage[1],
         bolt->damage[2], bolt->damage[3], bolt->damage[4]);
    CALL(world, Projectile_SetTypeAndElement, config, 1, 0);
    CALL(world, Projectile_SetVariant, config, 0);
    return CALL(world, Projectile_Spawn, config, position);
}

static uint32_t projectile(struct World *world, unsigned slot)
{
    if (slot >= 32 || !(read32(world, world->projectiles + Manager_mask) & (1u << slot)))
        return 0;
    uint32_t entries = read32(world, world->projectiles + Manager_entries);
    if (!is_ram(entries))
        fail("invalid projectile pool");
    return entries + slot * Entry_size;
}

static struct Bolt snapshot_bolt(struct World *world, uint32_t entry)
{
    uint32_t config = entry + Entry_params;
    struct Bolt bolt = {
        .heading = read8(world, config + Projectile_heading),
        .lifetime = read16(world, config + Projectile_lifetime),
        .speed = read32(world, config + Projectile_speed),
    };
    for (unsigned i = 0; i < 5; ++i)
        bolt.damage[i] = read32(world, config + Projectile_damage + 4 * i);
    return bolt;
}

static void place_player(struct World *world, struct Position position)
{
    write_position(world, world->scratch, position);
    CALL(world, Player_SetPositionAndSave, player(world), world->scratch);
}

static void set_sun_exposure(struct World *world)
{
    uint32_t flags = game(world) + Game_flags;
    write32(world, flags, read32(world, flags) | SOLAR_EXPOSURE);
}

static int16_t health(struct World *world, uint32_t actor)
{
    return (int16_t)read16(world, actor + Actor_health);
}

struct GhoulTransit {
    struct Position motion;
    uint32_t frame;
    uint16_t health, hit_lock, disc_cooldown, throws_left;
    uint8_t heading;
};

static struct GhoulTransit snapshot_ghoul(struct World *world, uint32_t actor)
{
    return (struct GhoulTransit){
        .motion = read_position(world, actor + Actor_motion),
        .frame = read16(world, actor + Actor_frame),
        .health = read16(world, actor + Actor_health),
        .hit_lock = read16(world, actor + Actor_hit_lock),
        .disc_cooldown = read16(world, actor + Ghoul_disc_cooldown),
        .throws_left = read16(world, actor + Ghoul_throw_count),
        .heading = read8(world, actor + Actor_heading),
    };
}

static uint32_t transfer_ghoul(struct World *from, struct World *to,
                              uint32_t actor, unsigned spawn, unsigned route)
{
    struct GhoulTransit state = snapshot_ghoul(from, actor);
    if (find_ghoul(to))
        fail("cannot transfer a duplicate Ghoul");
    script(to, spawn, (uint32_t[]){ route }, 1);
    uint32_t arrival = find_ghoul(to);
    if (!arrival)
        fail("native Ghoul constructor failed at the destination");
    write_position(to, arrival + Actor_motion, state.motion);
    write16(to, arrival + Actor_frame, state.frame);
    write16(to, arrival + Actor_health, state.health);
    write16(to, arrival + Actor_hit_lock, state.hit_lock);
    write16(to, arrival + Ghoul_disc_cooldown, state.disc_cooldown);
    write16(to, arrival + Ghoul_throw_count, state.throws_left);
    write8(to, arrival + Actor_heading, state.heading);
    uint32_t destroy = read32(from, actor + Actor_destroy);
    if ((destroy & ~1u) != Ghoul_Destroy)
        fail("Ghoul was not installed with its native destructor");
    CALL(from, Ghoul_Destroy, actor);
    CALL(from, Heap_Free, actor);
    if (find_ghoul(from) || health(to, arrival) != (int16_t)state.health)
        fail("Ghoul identity or health changed in transit");
    printf("TRANSFER id=%04x hp=%d from=%s:%08x to=%s:%08x heading=%u timer=%u\n",
           GHOUL_ID, (int16_t)state.health, from->name, actor, to->name, arrival,
           state.heading, state.frame);
    return arrival;
}

static void shot(struct World *world, const char *directory, const char *name)
{
    char path[1024];
    if (snprintf(path, sizeof(path), "%s/%s.ppm", directory, name) >= (int)sizeof(path))
        fail("frame path is too long");
    FILE *image = fopen(path, "wb");
    if (!image)
        fail(strerror(errno));
    fprintf(image, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
    for (unsigned i = 0; i < WIDTH * HEIGHT; ++i) {
        uint32_t pixel = world->pixels[i];
        uint8_t rgb[] = { pixel, pixel >> 8, pixel >> 16 };
        fwrite(rgb, 1, sizeof(rgb), image);
    }
    if (fclose(image))
        fail(strerror(errno));
}

static void inspect(struct World *world)
{
    uint32_t ghoul = find_ghoul(world);
    struct Position pos = read_position(world, player(world) + Player_position);
    printf("%s scene=%" PRIu32 " sun=%d player=(%d,%d,%d) ",
           world->name, read32(world, game(world) + Game_scene), sunlight(world),
           pos.x, pos.y, pos.z);
    if (ghoul) {
        pos = read_position(world, ghoul + Actor_position);
        printf("ghoul=%08x hp=%d pos=(%d,%d,%d) heading=%u state=%u phase=%u behavior=%u flags=%08x\n",
               ghoul, (int16_t)read16(world, ghoul + Actor_health), pos.x, pos.y, pos.z,
               read8(world, ghoul + Actor_heading), read8(world, ghoul + Actor_state),
               read8(world, ghoul + Actor_phase), read8(world, ghoul + Actor_behavior),
               read32(world, ghoul + Actor_flags));
    } else {
        puts("ghoul=none");
    }
}

int main(int argc, char **argv)
{
    if (argc != 5)
        fail("expected ROM, checkpoint, spawn procedure, and output directory");
    mLogSetDefaultLogger(&logger);
    struct World noon = {0}, midnight = {0};
    start_world(&noon, argv[1], argv[2], "noon");
    start_world(&midnight, argv[1], argv[2], "midnight");
    const uint32_t spawn = strtoul(argv[3], NULL, 10);
    noon.reading = SENSOR_BRIGHT;
    frames(&noon, 150, 0);
    frames(&midnight, 150, 0);
    place_player(&noon, (struct Position){1664, 256, 2176, 0});
    place_player(&midnight, (struct Position){1800, 256, 2176, 0});
    frames(&noon, 60, 0);
    frames(&midnight, 60, 0);
    script(&midnight, spawn, (uint32_t[]){ 1 }, 1);
    uint32_t ghoul = find_ghoul(&midnight);
    if (!ghoul)
        fail("Ghoul was not found");
    frames(&midnight, 1, 0);
    inspect(&noon);
    inspect(&midnight);
    shot(&noon, argv[4], "noon");
    shot(&midnight, argv[4], "midnight");

    struct Bolt bolt = {.heading = 0, .lifetime = 60, .speed = 40,
                        .damage = { 16, 1, 16, 50, 20 }};
    int32_t slot = launch(&noon, (struct Position){1664, 456, 2176, 0}, &bolt);
    if (slot < 0)
        fail("noon projectile allocation failed");
    printf("LAUNCH slot=%d sun=%d\n", slot, sunlight(&noon));
    for (unsigned i = 0; i < 24; ++i) {
        frames(&noon, 1, 0);
        uint32_t entry = projectile(&noon, slot);
        if (!entry)
            break;
        struct Position at = read_position(&noon, entry + Entry_position);
        printf("BOLT frame=%u position=(%d,%d,%d)\n", i, at.x, at.y, at.z);
        if (at.x >= 2050) {
            bolt = snapshot_bolt(&noon, entry);
            CALL(&noon, Task4E01_RemoveEntry, slot);
            struct Position target = read_position(&midnight, ghoul + Actor_position);
            target.x -= 240;
            target.y += 200;
            slot = launch(&midnight, target, &bolt);
            printf("RELAY slot=%d sun=%d\n", slot, sunlight(&midnight));
            if (slot < 0)
                fail("midnight projectile allocation failed");
            break;
        }
    }
    frames(&midnight, 12, 0);
    inspect(&midnight);
    shot(&midnight, argv[4], "impact");
    set_sun_exposure(&noon);
    uint32_t arrival = transfer_ghoul(&midnight, &noon, ghoul, spawn, 1);
    inspect(&noon);
    frames(&noon, 2, 0);
    printf("EXPOSURE sun=%d hp=%d\n", sunlight(&noon), health(&noon, arrival));
    frames(&noon, 8, 0);
    shot(&noon, argv[4], "sunlight");
    noon.core->deinit(noon.core);
    midnight.core->deinit(midnight.core);
    return 0;
}
