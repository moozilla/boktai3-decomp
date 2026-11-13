#include "player_burst.h"

void PlayerTransition_StepReveal(struct PlayerOrbitEffect *effect)
{
    u16 *ticks = &effect->phaseFrame;
    if (*ticks == 0) {
        Sound_PlaySong(0x1b0);
        (*ticks)++;
    }
    gPlayers[0]->animation.flags |= 1;
    ActorShadow_Enable(gPlayers[0]->shadow);
    if (Anim_Step(&effect->drawable, &effect->animationData)) {
        gPlayers[0]->tetherMode = 0;
        gPlayers[0]->facing = 5;
        gPlayers[0]->heading = 3;
        gPlayers[0]->side = 1;
        PlayerBurst_SetStateCallback(effect, PlayerBurst_UpdateShutdown);
    }
}

static inline void ApplyFlagMask(u32 *a, u32 m)
{
    *a &= m;
}

void PlayerBurst_UpdateShutdown(struct PlayerOrbitEffect *effect)
{
    u16 *frame;
    effect->drawable.flags |= 1;
    frame = &effect->phaseFrame;
    if (*frame == 0) {
        ApplyFlagMask(&gEnginePauseFlags, ~4);
        gEngineFlags &= ~1;
    }
    (*frame)++;
    if (*frame <= 5)
        Collider_Refresh(&effect->collider);
    else
        Task_Kill(effect);
}

s32 PlayerBurst_Update(struct PlayerOrbitEffect *effect)
{
    PlayerOrbitEffect_UpdateParticles(effect);
    effect->updateState(effect);
    return 0;
}

s32 PlayerBurst_Destroy(struct PlayerOrbitEffect *effect)
{
    struct PlayerOrbitParticle *particle;
    s32 remaining;
    Anim_Remove(&effect->drawable);
    particle = effect->particles;
    remaining = 15;
    do {
        Effect_Remove(particle);
        particle++;
        remaining--;
    } while (remaining >= 0);
    return 0;
}

void PlayerTransition_LoadAnimation(struct PlayerOrbitEffect *effect)
{
    struct PlayerOrbitResource *resource = ScriptProc_Start(0xcb05, 0xde23);
    if (resource) {
        effect->animationData = *resource;
        ResourceHeader_Relocate(&effect->animationData, resource);
        Widget_InitLinked(&effect->drawable, &effect->animationData, 0, 0x9000, 2, 0, 0x3c, &effect->owner->position);
        Anim_SetKeyframes(&effect->drawable, &effect->animationData, 0xe4, 1, 0);
        effect->drawable.attributes = 0x33;
        effect->drawable.attachment = (void *)effect->owner->actionVariantResource;
    }
}

void PlayerTransition_InitCollider(struct PlayerOrbitEffect *effect)
{
    struct ContactPackedVector size, offset;
    struct ContactCollider *collider = &effect->collider;
    size.x = 30000;
    size.y = 30000;
    size.z = 30000;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    Collider_Init(collider, 0, 0x3001, 0, (u16)(0x10000 << effect->owner->movementRequestBlocked >> 16), &size, &offset);
    Collider_SetAttackProperties(collider, effect->owner->maximumStatA, 50, 0, 0x40000, 50);
    Collider_SetCallback(collider, 0, effect);
    Collider_SetPosition(collider, &effect->owner->position, 0);
}

extern const s16 gUnk_086149C4[];

static inline u32 RandomByte(const u16 *table)
{
    struct RandomCursorBits cursor;
    cursor.index = gRandomIndex + 1;
    gRandomIndex = cursor.index;
    return (u8)table[gRandomIndex];
}

// confidence=low: initializes sixteen radial particles around the attached player.

void PlayerBurst_InitializeParticles(struct PlayerOrbitEffect *effect)
{
    s32 slotIndex;
    const u16 *table = gRandomTable;
    u32 initialAngle = RandomByte(table);
    const u16 *randomTable;
    void **sheet;
    struct PlayerOrbitParticle *particle;
    struct PlayerOrbitParticleData *data;
    u32 phase;
    effect->resource = AnimData_FindEntry(0x1C1E);
    slotIndex = 0;
    sheet = &effect->resource;
    randomTable = table;
    phase = 0;
    data = &effect->particles[0].data;
    particle = effect->particles;
    for (; slotIndex <= 15; slotIndex++) {
        const s16 *cosineTable;
        const s16 *sineTable;
        ParticleSprite_Initialize(particle, *sheet, 0);
        Effect_SetOrigin(particle, -4, -4);
        Effect_SetPalette(particle, 1);
        data->motion.angle = (initialAngle + phase) + (ParticleRandom_ReadSample(randomTable) & 7);
        data->motion.angularSpeed = (ParticleRandom_ReadSample(randomTable) & 3) + 7;
        data->motion.radius = (((s32)ParticleRandom_ReadSample(randomTable) >> 3) & 0x5F) + 0x60;
        data->motion.riseSpeed = ((slotIndex & 3) << 1) + 1;
        data->motion.expandDelay = (ParticleRandom_ReadSample(randomTable) & 31) + 8;
        {
            s32 radius = data->motion.radius;
            cosineTable = gUnk_086149C4;
            radius = TruncateOrbitOffset(radius * cosineTable[(data->motion.angle + 64) & 255]);
            data->position.unsignedCoordinates.x = effect->owner->position.x + radius;
        }
        data->position.unsignedCoordinates.y = effect->owner->position.y;
        {
            s32 radius = data->motion.radius;
            sineTable = gUnk_086149C4;
            radius = TruncateOrbitOffset(radius * sineTable[data->motion.angle]);
            data->position.unsignedCoordinates.z = effect->owner->position.z + radius;
        }
        particle->priority = 2;
        data->attribute = 0xEC;
        {
            u16 sample = ParticleRandom_ReadSample(randomTable);
            u32 frame = sample & 7;
            data->motion.animationPhase = frame;
            if (frame <= 3)
                SpriteDrawable_SelectTileFrame(particle, *sheet, 4);
            else
                SpriteDrawable_SelectTileFrame(particle, *sheet, 5);
        }
        data->motion.animationPhase = 0;
        data->motion.state = 0;
        data->motion.lifetime = (ParticleRandom_ReadSample(randomTable) & 15) + 56;
        data->motion.active = 1;
        phase += 16;
        data = (struct PlayerOrbitParticleData *)((u8 *)data + sizeof(*particle));
        particle++;
        cosineTable = gUnk_086149C4;
        sineTable = gUnk_086149C4;
    }
}

s32 PlayerStatEffect_Initialize(struct PlayerOrbitEffect *effect, struct Player *player)
{
    effect->owner = player;
    PlayerTransition_LoadAnimation(effect);
    PlayerTransition_InitCollider(effect);
    PlayerBurst_InitializeParticles(effect);
    PlayerBurst_SetStateCallback(effect, PlayerOrbitEffect_UpdateIntro);
    gEngineFlags |= 1;
    effect->targetStatA = effect->owner->currentStatA >> 1;
    if (effect->targetStatA == 0)
        effect->targetStatA = 1;
    effect->recoveryStep = Div(effect->owner->currentStatA - effect->targetStatA, 72) + 1;
    return 0;
}

void *PlayerBurst_Create(struct Player *owner)
{
    struct PlayerOrbitEffect *effect = Task_Create(0xb, sizeof(*effect));
    if (effect != 0) {
        Task_SetCallbacks(effect, (void (*)(void *))PlayerBurst_Update, (void (*)(void *))PlayerBurst_Destroy);
        if (PlayerStatEffect_Initialize(effect, owner) < 0) {
            Task_Kill(effect);
            return 0;
        }
    }
    return effect;
}

s32 FrameDisplay_GetCompactFrameIndex(struct ActorDebris *display)
{
    s32 frame = display->animation->frames[display->animation->frameIndex].frame;
    if ((u32)(frame - 0xeb) <= 0x3a) {
        if (frame == 0xff)
            frame = 0xfe;
        if (frame == 0x100)
            frame = 0xff;
        if (frame == 0x101)
            frame = 0x100;
        if (frame == 0x10b)
            frame = 0x10a;
        if (frame == 0x10c)
            frame = 0x10b;
        if (frame == 0x10d)
            frame = 0x10c;
        if (frame == 0x117)
            frame = 0x116;
        if (frame == 0x118)
            frame = 0x117;
        if (frame == 0x119)
            frame = 0x118;
        if (frame == 0x123)
            frame = 0x122;
        if (frame == 0x124)
            frame = 0x123;
        if (frame == 0x125)
            frame = 0x124;
        if (frame > 0x101)
            frame--;
        if (frame > 0x10d)
            frame--;
        if (frame > 0x119)
            frame--;
        return frame - 0xaa;
    }
    if ((u32)(frame - 0xaa) <= 0x40)
        return frame - 0xaa;
    return -1;
}

static inline void SetFrame(struct ContactSwarmSprite *sprite, s32 frame)
{
    sprite->frame = frame;
}

void FrameDisplay_UpdateSprite(struct ActorDebris *display)
{
    s32 frame = FrameDisplay_GetCompactFrameIndex(display);
    if (frame != display->compactFrame || (display->sprite.flags & 4) != *display->flip) {
        display->compactFrame = frame;
        if (frame == -1) {
            display->sprite.flags |= 1;
        } else {
            display->sprite.flags &= ~1;
            SetFrame(&display->sprite, frame);
        }
        if (*display->flip)
            display->sprite.flags |= 4;
        else
            display->sprite.flags &= ~4;
    }
    display->sprite.position = *(struct ContactPosition *)&display->animation->position;
    display->sprite.priority = 1;
}

s32 ActorDebris_Update(struct ActorDebris *display)
{
    u32 mask = 1;
    if (display->flags & mask) {
        display->sprite.flags |= mask;
        return 0;
    }
    FrameDisplay_UpdateSprite(display);
    display->frame++;
}

s32 ActorDebris_Destroy(struct ActorDebris *display)
{
    Sprite_Remove(&display->sprite);
}

s32 ActorDebris_Init(struct ActorDebris *display, struct PlayerOrbitDrawable *animation, const u8 *heading, const u8 *flip)
{
    struct ContactSwarmGraphics *graphics = &display->graphics;
    struct ContactSwarmSprite *sprite = &display->sprite;
    u32 zero;
    AnimData_Load(graphics, 0xB250);
    Sprite_Init(sprite, graphics, 1);
    zero = 0;
    sprite->frame = zero;
    sprite->position = *(struct ContactPosition *)&animation->position;
    display->frame = zero;
    display->compactFrame = zero;
    display->animation = animation;
    display->heading = heading;
    display->flip = flip;
    return 0;
}

void VariantSprite_SelectAnimation(struct ActorDebris *arg, u32 variant)
{
    struct ActorDebris *display = arg;
    switch (variant) {
        case 0:
            AnimData_Load(&display->graphics, 0xB250);
            Sprite_ApplyAnimation(&display->sprite, &display->graphics);
            break;
        case 1:
            AnimData_Load(&display->graphics, 0xB290);
            Sprite_ApplyAnimation(&display->sprite, &display->graphics);
            break;
        case 2:
            AnimData_Load(&display->graphics, 0xB270);
            Sprite_ApplyAnimation(&display->sprite, &display->graphics);
            break;
        case 3:
            AnimData_Load(&display->graphics, 0xB2B0);
            Sprite_ApplyAnimation(&display->sprite, &display->graphics);
            break;
        case 4:
            AnimData_Load(&display->graphics, 0xB2D0);
            Sprite_ApplyAnimation(&display->sprite, &display->graphics);
            break;
    }
}

void *ActorDebris_Create(struct PlayerOrbitDrawable *animation, const u8 *heading, const u8 *flip)
{
    struct ActorDebris *display = Task_Create(5, sizeof(*display));
    if (display != 0) {
        Task_SetCallbacks(display, (void (*)(void *))ActorDebris_Update, (void (*)(void *))ActorDebris_Destroy);
        if (ActorDebris_Init(display, animation, heading, flip) < 0) {
            Task_Kill(display);
            return 0;
        }
    }
    return display;
}

void ActorDebris_Hide(struct ActorDebris *display)
{
    if (display != 0) {
        u32 mask = 1;
        display->flags |= mask;
        display->sprite.flags |= mask;
    }
}

void ActorDebris_Show(struct ActorDebris *display)
{
    if (display != 0) {
        u32 mask = ~1;
        display->flags &= mask;
        display->sprite.flags &= mask;
    }
}
