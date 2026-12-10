// Proximity ownership by Morton proximity (the mirror of netphysd NetphysProximity.h): an island goes to the present player whose hand point shares the
// longest Morton prefix with the island's centre. The shared prefix of two points is the depth of the smallest
// octree cell holding both: per axis, the leading zeros of (a xor b) on the offset Int64 micrometres; the Morton
// interleave makes the shared prefix the least of the three. Integers only, so every side picks the same owner.

const OFFSET = 1n << 63n;
const MASK = (1n << 64n) - 1n;

const leadingZeros64 = (v) => (v === 0n ? 64 : 64 - v.toString(2).length);

// Octree depth of the smallest cell holding both points (64 for the same point); points are [x, y, z] BigInt µm.
export function sharedLevel(a, b) {
	let level = 64;
	for (let axis = 0; axis < 3; axis++) {
		const z = leadingZeros64(((a[axis] + OFFSET) ^ (b[axis] + OFFSET)) & MASK);
		if (z < level) level = z;
	}
	return level;
}

// The 192-bit Morton key, x leading each triple as in NetphysMorton.h; used only to break a tie in level.
export function mortonKey(p) {
	const u = p.map((c) => (c + OFFSET) & MASK);
	let key = 0n;
	for (let bit = 63n; bit >= 0n; bit--)
		for (let axis = 0; axis < 3; axis++) key = (key << 1n) | ((u[axis] >> bit) & 1n);
	return key;
}

// RADIUS_LEVEL 44: cells of 2^20 µm (1.05 m). An island needs a player at least this deep to be owned by one.
export const RADIUS_LEVEL = 44;
// A challenger takes a current owner's island only when it is this many levels deeper (hysteresis).
export const HYSTERESIS_LEVELS = 2;

// One island's owner this pass: 0 is the server. `players` is [{ player, point }], `holder` pins the island.
export function pickOwner(centre, players, current = 0, holder = 0, radiusLevel = RADIUS_LEVEL,
	hysteresisLevels = HYSTERESIS_LEVELS) {
	if (holder) return holder;
	const centreKey = mortonKey(centre);
	let best = null;
	for (const { player, point } of players) {
		const level = sharedLevel(centre, point);
		if (level < radiusLevel) continue;
		const keyDistance = mortonKey(point) > centreKey ? mortonKey(point) - centreKey : centreKey - mortonKey(point);
		if (!best || level > best.level || (level === best.level && (keyDistance < best.keyDistance ||
			(keyDistance === best.keyDistance && player < best.player)))) best = { player, level, keyDistance };
	}
	const incumbent = players.find((p) => p.player === current);
	if (current && incumbent) {
		const level = sharedLevel(centre, incumbent.point);
		if (level >= radiusLevel && !(best && best.player !== current && best.level >= level + hysteresisLevels))
			return current;
	}
	return best ? best.player : 0;
}
