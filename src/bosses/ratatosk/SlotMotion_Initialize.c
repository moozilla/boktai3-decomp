#include "bosses/ratatosk/particle_config_layout.h"
#include "global.h"
void SlotMotion_UpdateNone(void);
void Memory_Clear(void *, u32);
void Ratatosk_SetParticleUpdateCallback(struct ParticleConfig *, u32);
void SlotMotion_Initialize(struct ParticleConfig *motion)
{
    Memory_Clear(motion, 0x18);
    Ratatosk_SetParticleUpdateCallback(motion, (u32)SlotMotion_UpdateNone);
    motion->duration = 0x14;
    motion->mode = 5;
    motion->angle = 0;
    motion->kind = 0;
    motion->scale = 0x1000;
}
