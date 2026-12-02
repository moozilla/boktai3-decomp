#ifndef BOKTAI3_PORTCOV_PROJECTION_H
#define BOKTAI3_PORTCOV_PROJECTION_H

/* portcov-v1 wire layout. Keep in sync with tools/portcov/projection.mjs.
 * The registry links new actors at the head, so serialize tail first.
 */
#define PORTCOV_ACTORS 20
#define PORTCOV_HEADER 20
#define PORTCOV_ACTOR_BYTES 14
#define PORTCOV_SAMPLE (PORTCOV_HEADER + PORTCOV_ACTORS * PORTCOV_ACTOR_BYTES)

static int cov_ram(uint32_t addr, unsigned size) {
	return addr >= 0x02000000 && addr < 0x02040000 && size <= 0x02040000 - addr;
}

static void cov_write(uint8_t* dest, uint32_t value, unsigned size) {
	for (unsigned n = 0; n < size; ++n) dest[n] = value >> (8 * n);
}

static bool cov_project(struct mCore* c, uint8_t* sample) {
	uint32_t game = c->rawRead32(c, 0x02000710, -1);
	uint32_t vars = c->rawRead32(c, 0x02000708, -1);
	uint32_t player = c->rawRead32(c, 0x02000580, -1);
	memset(sample, 0, PORTCOV_SAMPLE);
	if (game) {
		if (!cov_ram(game, 0x5A8)) return false;
		cov_write(sample, c->rawRead32(c, game + 0x5A4, -1), 4);
		cov_write(sample + 6, c->rawRead16(c, game + 0x28, -1), 2);
		sample[18] |= 1;
	}
	if (vars) {
		if (!cov_ram(vars, 0x3E)) return false;
		cov_write(sample + 4, c->rawRead16(c, vars + 0x3C, -1), 2);
		sample[18] |= 2;
	}
	if (player) {
		if (!cov_ram(player, 0x426)) return false;
		cov_write(sample + 8, c->rawRead16(c, player + 0x424, -1), 2);
		for (int i = 0; i < 3; ++i)
			cov_write(sample + 10 + i * 2, c->rawRead16(c, player + 0x30 + i * 2, -1), 2);
		sample[18] |= 4;
	}
	cov_write(sample + 16, (uint16_t)~c->busRead16(c, 0x04000130) & 0x3FF, 2);
	uint32_t actors[PORTCOV_ACTORS];
	unsigned count = 0;
	/* The manager destructor frees the list and only clears the manager global. */
	uint32_t head = c->rawRead32(c, 0x020004A8, -1) ? c->rawRead32(c, 0x020004AC, -1) : 0;
	for (uint32_t node = head; node; node = c->rawRead32(c, node, -1)) {
		if (!cov_ram(node, 8)) return false;
		uint32_t actor = c->rawRead32(c, node + 4, -1);
		if (!actor && !c->rawRead32(c, node, -1)) break; /* registry sentinel */
		if (count == PORTCOV_ACTORS || !cov_ram(actor, 0x9E)) return false;
		actors[count++] = actor;
	}
	sample[19] = count;
	for (unsigned i = 0; i < count; ++i) {
		uint32_t actor = actors[count - i - 1];
		uint8_t* row = sample + PORTCOV_HEADER + i * PORTCOV_ACTOR_BYTES;
		row[0] = c->rawRead8(c, actor + 0x98, -1);
		cov_write(row + 2, c->rawRead16(c, actor + 0x9C, -1), 2);
		for (int n = 0; n < 3; ++n)
			cov_write(row + 4 + n * 2, c->rawRead16(c, actor + 0x5C + n * 2, -1), 2);
		cov_write(row + 10, c->rawRead32(c, actor + 0x50, -1), 4);
	}
	return true;
}
#endif
