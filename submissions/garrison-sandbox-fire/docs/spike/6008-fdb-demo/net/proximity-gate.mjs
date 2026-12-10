// The Morton-proximity owner rule: nearest by shared prefix wins, the radius is a level, hysteresis holds,
// a holder pins, an absent owner returns the island to the server. Planted: a rule that ignores hysteresis flips.
import { suite } from "./check.mjs";
import { sharedLevel, pickOwner, RADIUS_LEVEL, HYSTERESIS_LEVELS } from "./proximity.mjs";

// FNV-1a of the picks over the seeded vectors; netphysd's proximity_differential asserts the same value.
const PROXIMITY_VECTOR_HASH = 1688783864277068402n;
const M64 = (1n << 64n) - 1n;
// The shared vector stream: a 64-bit LCG (Knuth MMIX constants), as in proximity_differential.cpp.
function runVectors(radiusLevel, hysteresisLevels) {
	let state = 1n;
	const next = () => ((state = (state * 6364136223846793005n + 1442695040888963407n) & M64) >> 16n);
	const spread = (range) => (next() % range) - range / 2n;
	let hash = 1469598103934665603n;
	for (let v = 0; v < 4096; v++) {
		const island = [spread(16000000n), spread(4000000n), spread(16000000n)];
		const count = Number(next() % 5n), players = [];
		for (let player = 1; player <= count; player++) {
			const x = island[0] + spread(1200000n), y = island[1] + spread(1200000n), z = island[2] + spread(1200000n);
			players.push({ player, point: [x, y, z] });
		}
		const current = Number(next() % 6n), holder = next() % 10n === 0n ? 9 : 0;
		const owner = pickOwner(island, players, current, holder, radiusLevel, hysteresisLevels);
		for (let b = 0; b < 4; b++) hash = ((hash ^ BigInt((owner >> (8 * b)) & 0xff)) * 1099511628211n) & M64;
	}
	return hash;
}

const m = (x, y, z) => [BigInt(Math.round(x * 1e6)), BigInt(Math.round(y * 1e6)), BigInt(Math.round(z * 1e6))];
const centre = m(0.1, 0.1, 0.1);
const eq = (got, want, what) => { if (got !== want) throw new Error(`${what}: got ${got}, want ${want}`); };

const s = suite("proximity-gate");
s.test("a point shares all 64 levels with itself", () => eq(sharedLevel(centre, centre), 64, "level"));
s.test("the nearer of two players wins", () =>
	eq(pickOwner(centre, [{ player: 1, point: m(0.9, 0.1, 0.1) }, { player: 2, point: m(0.15, 0.1, 0.1) }]), 2, "owner"));
s.test("nobody within the radius level: the server owns it", () =>
	eq(pickOwner(centre, [{ player: 1, point: m(40, 0, 0) }]), 0, "owner"));
s.test("the current owner keeps it against a slightly nearer player", () => {
	const players = [{ player: 1, point: m(0.5, 0.1, 0.1) }, { player: 2, point: m(0.2, 0.1, 0.1) }];
	eq(pickOwner(centre, players, 1), 1, "owner");
});
s.test("a much nearer player takes it", () => {
	const players = [{ player: 1, point: m(0.9, 0.1, 0.1) }, { player: 2, point: m(0.1001, 0.1, 0.1) }];
	eq(pickOwner(centre, players, 1), 2, "owner");
});
s.test("a holder pins the island", () =>
	eq(pickOwner(centre, [{ player: 2, point: m(0.1, 0.1, 0.1) }], 0, 7), 7, "owner"));
s.test("an owner who left gives it back", () => eq(pickOwner(centre, [], 1), 0, "owner"));
s.test("planted: without hysteresis the slightly nearer player would take it", () => {
	const players = [{ player: 1, point: m(0.5, 0.1, 0.1) }, { player: 2, point: m(0.2, 0.1, 0.1) }];
	const levels = players.map((p) => sharedLevel(centre, p.point));
	if (!(levels[1] > levels[0])) throw new Error(`control is vacuous: levels ${levels}`);
	eq(pickOwner(centre, players, 0), 2, "owner with no incumbent");
});
s.test("an exact tie goes to the lower player id", () =>
	eq(pickOwner(centre, [{ player: 3, point: m(0.3, 0.1, 0.1) }, { player: 2, point: m(0.3, 0.1, 0.1) }]), 2, "owner"));
const vectorHash = runVectors(RADIUS_LEVEL, HYSTERESIS_LEVELS);
s.test("seeded vectors hash to netphysd's value", () => eq(vectorHash, PROXIMITY_VECTOR_HASH, "hash"));
s.test("planted: hysteresis 0 changes the picks", () => {
	if (runVectors(RADIUS_LEVEL, 0) === vectorHash) throw new Error("hysteresis is not exercised");
});
s.test("planted: radius level 43 changes the picks", () => {
	if (runVectors(RADIUS_LEVEL - 1, HYSTERESIS_LEVELS) === vectorHash) throw new Error("the radius is not exercised");
});
s.test("the radius level is a 2^20 µm cell", () => eq(RADIUS_LEVEL, 44, "level"));
await s.run();
