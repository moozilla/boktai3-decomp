/* Local mGBA test entry. Run the cartridge routine over all inventory pairs.
 * The game normally initializes gGameState before opening the menu. Here the
 * whole input lives in two slots of a temporary GameState in EWRAM. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

struct Entry {
    u8 kind, unused;
    u16 condition;
    u32 modifierA, modifierB;
    u8 grade, cue;
    u16 spare;
};

typedef void (*Compute)(u32, u32, struct Entry *);

void Run(void)
{
    Compute compute = (Compute)0x0801B601;
    u8 *game = (u8 *)0x02001000;
    struct Entry *entry = (struct Entry *)(game + 0x1C0);
    struct Entry *out = (struct Entry *)0x02002000;
    unsigned kind, item, grade, broken;

    *(u8 *volatile *)0x02000710 = game;
    for (kind = 0; kind < 49; kind++) {
        entry->kind = kind;
        entry->modifierA = 1;
        entry->modifierB = 2;
        for (item = 0; item < 48; item++) {
            *(u16 *)(game + 0x160) = item;
            for (grade = 0; grade < 3; grade++) {
                entry->grade = grade;
                entry->cue = *(u8 *)(0x08E6092C + 32 * kind + 21 + grade);
                for (broken = 0; broken < 2; broken++) {
                    entry->condition = broken ? 0 : 1000;
                    compute(0, 0, out++);
                }
            }
        }
    }
    *(volatile u32 *)out = 0x12345678;
    for (;;) {
    }
}
