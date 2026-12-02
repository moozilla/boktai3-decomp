#ifndef BOKTAI3_PORTCOV_PROJECTION_H
#define BOKTAI3_PORTCOV_PROJECTION_H

/* portcov-v3 wire layout. Keep in sync with tools/portcov/projection.mjs.
 * Counts describe the following packed room, scene and boss actor rows.
 */
#define PORTCOV_ROOMS 20
#define PORTCOV_SCENE_ACTORS 64
#define PORTCOV_BOSSES 16
#define PORTCOV_HEADER 24
#define PORTCOV_ACTOR_BYTES 48
#define PORTCOV_SAMPLE (PORTCOV_HEADER + (PORTCOV_ROOMS + PORTCOV_SCENE_ACTORS + PORTCOV_BOSSES) * PORTCOV_ACTOR_BYTES)

static int cov_ram(uint32_t addr, unsigned size) {
	return addr >= 0x02000000 && addr < 0x02040000 && size <= 0x02040000 - addr;
}

static void cov_write(uint8_t* dest, uint32_t value, unsigned size) {
	for (unsigned n = 0; n < size; ++n) dest[n] = value >> (8 * n);
}

static unsigned cov_sample_size(const uint8_t* sample) {
	if (sample[19] > PORTCOV_ROOMS || sample[20] > PORTCOV_SCENE_ACTORS || sample[21] > PORTCOV_BOSSES)
		return 0;
	return PORTCOV_HEADER + (sample[19] + sample[20] + sample[21]) * PORTCOV_ACTOR_BYTES;
}

static void cov_actor(struct mCore* c, uint8_t* row, uint32_t type, uint32_t id, uint32_t position,
                      uint32_t hp, unsigned health_fields, unsigned family, bool position32) {
	memset(row, 0, PORTCOV_ACTOR_BYTES);
	cov_write(row, type, 4);
	cov_write(row + 4, id, 4);
	for (unsigned n = 0; n < 3; ++n) {
		uint32_t value = position32 ? c->rawRead32(c, position + n * 4, -1)
		                            : (int32_t)(int16_t)c->rawRead16(c, position + n * 2, -1);
		cov_write(row + 8 + n * 4, value, 4);
	}
	for (unsigned n = 0; n < health_fields; ++n)
		cov_write(row + 24 + n * 2, c->rawRead16(c, hp + n * 2, -1), 2);
	row[20] = family;
	row[21] = health_fields;
}

struct CovBossLayout { uint16_t position, health; unsigned fields; bool position32; };

static struct CovBossLayout cov_boss_layout(uint32_t destroy) {
	switch (destroy) {
	case 0x08028F48: /* Count */
	case 0x0802BF88: /* Nidhoggr duel */
	case 0x081A2C3C: /* Hresvelgr */
	case 0x081ADD9C: /* Vanargand composite */
	case 0x0817FDA0: /* Sabata */
	case 0x081FAD74: /* Ratatosk */
		return (struct CovBossLayout){ 0x54, 0x94, 1, false };
	case 0x081F1BF8: /* Vanargand head moves and collides in its own fixed-point coordinates. */
		return (struct CovBossLayout){ 0x268, 0x94, 1, true };
	case 0x0819744C: /* Nidhoggr */
	case 0x081975B0: /* Nidhoggr cutscene */
		/* Total life, nine part HP fields, then two group HP fields. */
		return (struct CovBossLayout){ 0x5404, 0x7276, 12, false };
	case 0x0818ADB4: /* Armor */
		return (struct CovBossLayout){ 0xD4, 0xB1C, 1, false };
	default:
		return (struct CovBossLayout){ 0, 0, 0, false };
	}
}

static unsigned cov_project(struct mCore* c, uint8_t* sample) {
	uint32_t game = c->rawRead32(c, 0x02000710, -1);
	uint32_t vars = c->rawRead32(c, 0x02000708, -1);
	uint32_t player = c->rawRead32(c, 0x02000580, -1);
	memset(sample, 0, PORTCOV_HEADER);
	if (game) {
		if (!cov_ram(game, 0x5A8)) return 0;
		cov_write(sample, c->rawRead32(c, game + 0x5A4, -1), 4);
		cov_write(sample + 6, c->rawRead16(c, game + 0x28, -1), 2);
		sample[18] |= 1;
	}
	if (vars) {
		if (!cov_ram(vars, 0x3E)) return 0;
		cov_write(sample + 4, c->rawRead16(c, vars + 0x3C, -1), 2);
		sample[18] |= 2;
	}
	if (player) {
		if (!cov_ram(player, 0x426)) return 0;
		cov_write(sample + 8, c->rawRead16(c, player + 0x424, -1), 2);
		for (int i = 0; i < 3; ++i)
			cov_write(sample + 10 + i * 2, c->rawRead16(c, player + 0x30 + i * 2, -1), 2);
		sample[18] |= 4;
	}
	cov_write(sample + 16, (uint16_t)~c->busRead16(c, 0x04000130) & 0x3FF, 2);

	uint8_t* row = sample + PORTCOV_HEADER;
	uint32_t actors[PORTCOV_SCENE_ACTORS];
	unsigned count = 0;
	/* DestroyManager clears the manager but leaves the freed list head. */
	uint32_t registry = c->rawRead32(c, 0x020004A8, -1);
	uint32_t head = registry ? c->rawRead32(c, 0x020004AC, -1) : 0;
	for (uint32_t node = head; node; node = c->rawRead32(c, node, -1)) {
		if (!cov_ram(node, 8)) return 0;
		uint32_t actor = c->rawRead32(c, node + 4, -1);
		if (!actor && !c->rawRead32(c, node, -1)) break; /* registry sentinel */
		if (count == PORTCOV_ROOMS || !cov_ram(actor, 0x9E)) return 0;
		actors[count++] = actor;
	}
	sample[19] = count;
	while (count) {
		uint32_t actor = actors[--count];
		cov_actor(c, row, c->rawRead8(c, actor + 0x98, -1), c->rawRead32(c, actor + 0x50, -1),
		          actor + 0x5C, actor + 0x9C, 1, 0, false);
		row += PORTCOV_ACTOR_BYTES;
	}

	uint32_t manager = c->rawRead32(c, 0x02000480, -1);
	if (manager) {
		if (!cov_ram(manager, 0x20)) return 0;
		for (uint32_t actor = c->rawRead32(c, manager + 0x1C, -1); actor;
		     actor = c->rawRead32(c, actor + 0x2EC, -1)) {
			if (count == PORTCOV_SCENE_ACTORS || !cov_ram(actor, 0x2F0)) return 0;
			actors[count++] = actor;
		}
		while (count) {
			uint32_t actor = actors[--count];
			if (!c->rawRead8(c, actor, -1)) continue;
			uint32_t resource = c->rawRead32(c, actor + 0x2BC, -1);
			uint32_t type = c->rawRead32(c, actor + 0x2E0, -1) & ~1u;
			if (resource >= 0x08000000 && resource <= 0x087FFFFD)
				type = ((uint32_t)c->rawRead16(c, resource, -1) << 8) | c->rawRead8(c, resource + 2, -1);
			cov_actor(c, row, type,
			          c->rawRead32(c, actor + 0x5C, -1), actor + 0x68, 0, 0, 1, false);
			row += PORTCOV_ACTOR_BYTES;
			sample[20]++;
		}
	}

	struct CovBoss { uint32_t task, type; uint16_t id, age; struct CovBossLayout layout; };
	struct CovBoss bosses[PORTCOV_BOSSES];
	uint16_t next_id = c->rawRead16(c, 0x03005240, -1);
	for (unsigned list = 8; list <= 9; ++list) {
		unsigned seen = 0;
		for (uint32_t task = c->rawRead32(c, 0x03005280 + list * 8, -1); task;
		     task = c->rawRead32(c, task + 4, -1)) {
			if (++seen > 1024 || !cov_ram(task, 0x14)) return 0;
			if (c->rawRead16(c, task + 0x12, -1) & 1) continue;
			uint32_t type = c->rawRead32(c, task + 0xC, -1) & ~1u;
			struct CovBossLayout layout = cov_boss_layout(type);
			if (!layout.fields) continue;
			if (count == PORTCOV_BOSSES || !cov_ram(task, layout.position + (layout.position32 ? 12 : 6)) ||
			    !cov_ram(task, layout.health + layout.fields * 2)) return 0;
			if (type == 0x0818ADB4) {
				if (!cov_ram(task, 0xB39)) return 0;
				type = 0x80000000u | c->rawRead8(c, task + 0xB38, -1);
			}
			uint16_t id = c->rawRead16(c, task + 0x10, -1);
			uint16_t age = next_id - id;
			unsigned at = count++;
			while (at && bosses[at - 1].age < age) {
				bosses[at] = bosses[at - 1];
				at--;
			}
			bosses[at] = (struct CovBoss){ task, type, id, age, layout };
		}
	}
	sample[21] = count;
	for (unsigned i = 0; i < count; ++i) {
		struct CovBoss boss = bosses[i];
		cov_actor(c, row, boss.type, boss.id, boss.task + boss.layout.position, boss.task + boss.layout.health,
		          boss.layout.fields, 2, boss.layout.position32);
		row += PORTCOV_ACTOR_BYTES;
	}
	return row - sample;
}
#endif
