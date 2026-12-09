static inline u32 dustScatter(u32 random, u32 coordinate)
{
    s32 value = coordinate - 128;
    return value + (u8)random;
}

static inline u32 frontEdge(u32 random, u32 coordinate)
{
    s32 value = coordinate + 120;
    return value + (random & 15);
}

static inline u32 backEdge(u32 random, u32 coordinate)
{
    s32 value = coordinate - 120;
    return value - (random & 15);
}

void PuzzleBlock_SpawnDirectionalDust(struct SceneObject *actor)
{
    struct ContactPosition size;
    struct ContactPosition point;
    s32 i;
    size.x = 32;
    size.y = 0;
    size.z = 32;
    for (i = 2; i >= 0; i--) {
        point = *(struct ContactPosition *)&actor->body.position;
        switch (actor->direction) {
            case 0:
                point.x = dustScatter(ParticleRandom_ReadDirectSample(gRandomTable), (u16)point.x);
                point.z = frontEdge(ParticleRandom_ReadDirectSample(gRandomTable), (u16)point.z);
                break;
            case 1:
                point.x = backEdge(ParticleRandom_ReadDirectSample(gRandomTable), (u16)point.x);
                point.z = dustScatter(ParticleRandom_ReadDirectSample(gRandomTable), (u16)point.z);
                break;
            case 2:
                point.x = dustScatter(ParticleRandom_ReadDirectSample(gRandomTable), (u16)point.x);
                point.z = backEdge(ParticleRandom_ReadDirectSample(gRandomTable), (u16)point.z);
                break;
            case 3:
                point.x = frontEdge(ParticleRandom_ReadDirectSample(gRandomTable), (u16)point.x);
                point.z = dustScatter(ParticleRandom_ReadDirectSample(gRandomTable), (u16)point.z);
                break;
        }
        SceneParticleBurst_CreateWithPause(&point, 0, &size, 1, 2, 4);
    }
}
