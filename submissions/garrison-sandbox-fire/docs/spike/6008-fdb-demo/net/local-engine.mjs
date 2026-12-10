// The cube engine in the page: AVBD, its kernels and the Lean runtime as threaded wasm (net/engine/, built by
// interactor-avbd-guest guest/build-wasm.sh TARGET=page at commit 8079317). One call is one 64 Hz tick of the
// guest netphysd runs: the same 64-byte ops in, the same frame out. Threads need a cross-origin isolated page,
// which itch.io serves.

export const ENGINE_SOURCE_COMMIT = "8079317";

export async function startEngine() {
	const { default: createCubeEngine } = await import("./engine/cube-engine.mjs");
	const engine = await createCubeEngine();
	if (engine._page_init() !== 0) throw new Error("the cube engine did not start");
	const sizeAddress = engine._malloc(4);
	let opsAddress = 0, opsCapacity = 0;
	return {
		// Steps once; returns a copy of the frame, since the next tick reuses the engine's buffer.
		tick(ops = new Uint8Array(0)) {
			if (ops.length > opsCapacity) {
				if (opsAddress) engine._free(opsAddress);
				opsCapacity = ops.length;
				opsAddress = engine._malloc(opsCapacity);
			}
			if (ops.length) engine.HEAPU8.set(ops, opsAddress);
			const frameAddress = engine._page_tick(opsAddress, ops.length, sizeAddress);
			const size = engine.HEAPU32[sizeAddress >> 2];
			return engine.HEAPU8.slice(frameAddress, frameAddress + size);
		},
	};
}
