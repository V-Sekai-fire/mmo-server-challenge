// The page's wasm engine steps exactly as the native build of the same commit: 300 ticks of the guest's scene give
// the frame hash native gives. A planted 299 ticks must miss it, so the hash is not a constant.
import { suite } from "./check.mjs";
import { startEngine } from "./local-engine.mjs";

const NATIVE_HASH_300 = 10813634279270395223n;

const fnv = (bytes) => {
	let h = 1469598103934665603n;
	for (const b of bytes) h = ((h ^ BigInt(b)) * 1099511628211n) & 0xffffffffffffffffn;
	return h;
};

async function hashAfter(ticks) {
	const engine = await startEngine();
	let frame = new Uint8Array(0);
	for (let t = 0; t < ticks; t++) frame = engine.tick();
	return fnv(frame);
}

const s = suite("engine-gate");
s.test("300 ticks in wasm give the native frame", async () => {
	const h = await hashAfter(300);
	if (h !== NATIVE_HASH_300) throw new Error(`hash ${h}, native ${NATIVE_HASH_300}`);
});
s.test("planted: 299 ticks miss the native frame", async () => {
	const h = await hashAfter(299);
	if (h === NATIVE_HASH_300) throw new Error("299 ticks gave the 300-tick hash; the gate cannot tell ticks apart");
});
await s.run();
process.exit(0);
