// Gates for how the page draws a cube that lands (net/feed-view.mjs). The predictor carries a falling
// cube's velocity past the sample before contact, and the correction that follows fades over 150 ms, so
// the page drew the cube up to 9 cm inside the floor. Replays two landings captured on the live page
// (net/landing_samples.json: each packet as it arrived and each instant the page drew the cube).
// Run: node net/landing-gate.mjs

import assert from "node:assert/strict";
import fs from "node:fs";
import { suite } from "./check.mjs";
import { Class, decode } from "./entity-packet.mjs";
import { quatToCodes } from "./rot.mjs";

const { test, run } = suite("landing gate");

const TICK_MS = 1000 / 64;
const DELTA_FAIL_TICKS = 2;
// The world guest's cube is a box of half-size 0.1 m on a floor at y = 0; at rest its centre is at 0.0998 m.
const HALF_EXTENT_UM = 100000;
const REST_HEIGHT_UM = 99800;
const TOLERANCE_UM = 1000;
const FLIGHT_FLOOR_UM = 200000; // above this the drawn cube is in free flight, far from any contact
const samples = JSON.parse(fs.readFileSync(new URL("./landing_samples.json", import.meta.url), "utf8"));

async function viewOf(options = {}) {
	const { FeedView } = await import("./feed-view.mjs");
	return new FeedView({ tickMs: TICK_MS, deltaFailTicks: DELTA_FAIL_TICKS, ...options });
}

// The drawn poses of one landing, the packets and the draws in the order the page met them.
function replay(view, landing) {
	const events = [
		...landing.packets.map(([atMs, hex]) => ({ atMs, packet: decode(Uint8Array.from(Buffer.from(hex, "hex"))) })),
		...landing.drawTimes.map((atMs) => ({ atMs })),
	].sort((a, b) => a.atMs - b.atMs || (a.packet ? -1 : 1));
	const drawn = [];
	for (const { atMs, packet } of events) {
		if (packet) view.receive(packet, atMs);
		else drawn.push({ atMs, pose: view.draw(landing.zone, landing.gid, atMs) });
	}
	return drawn.filter(({ pose }) => pose);
}

for (const landing of samples.landings) {
	test(`${landing.name}: the cube is never drawn below its rest height less 1 mm`, async () => {
		const drawn = replay(await viewOf({ contactHalfExtentUm: HALF_EXTENT_UM }), landing);
		const lowest = drawn.reduce((low, entry) => (entry.pose.posUm[1] < low.pose.posUm[1] ? entry : low));
		assert.ok(lowest.pose.posUm[1] >= REST_HEIGHT_UM - TOLERANCE_UM,
			`drawn at y = ${(lowest.pose.posUm[1] / 1e6).toFixed(4)} m at ${lowest.atMs} ms; the floor holds its centre at ${REST_HEIGHT_UM / 1e6} m`);
	});

	test(`${landing.name}: in free flight the cube is drawn exactly where the predictor puts it`, async () => {
		const free = replay(await viewOf(), landing);
		const constrained = replay(await viewOf({ contactHalfExtentUm: HALF_EXTENT_UM }), landing);
		let compared = 0;
		free.forEach(({ atMs, pose }, index) => {
			if (pose.posUm[1] < FLIGHT_FLOOR_UM) return;
			compared++;
			for (let axis = 0; axis < 3; axis++) {
				assert.equal(constrained[index].pose.posUm[axis], pose.posUm[axis], `axis ${axis} at ${atMs} ms`);
			}
		});
		assert.ok(compared > 50, `only ${compared} draws in flight`);
	});
}

// A cube that lands on an edge rests higher than one on a face: the floor holds its lowest corner, not its centre.
test("a cube falling tilted 45 degrees is drawn with no corner below the floor", async () => {
	const view = await viewOf({ contactHalfExtentUm: HALF_EXTENT_UM });
	const s = Math.sin(Math.PI / 8), c = Math.cos(Math.PI / 8);
	const quat = { x: 0, y: 0, z: s, w: c }; // 45 degrees about z
	const rot = quatToCodes(quat);
	const edgeRestUm = Math.round(HALF_EXTENT_UM * Math.SQRT2);
	const fallCode = -4000; // about 3.9 m/s down
	let atMs = 0;
	for (let tick = 0; tick < 4; tick++, atMs += TICK_MS) {
		view.receive({
			gid: 1, subIndex: 7, classOwner: Class.prop << 24, hlc: BigInt(tick + 1), tick: BigInt(tick),
			posUm: [0n, BigInt(edgeRestUm + 60000 * (4 - tick)), 0n], vel: [0, fallCode, 0], accel: [0, 0, 0], rot, angVel: [0, 0, 0],
		}, atMs);
	}
	for (let drawMs = atMs; drawMs < atMs + 6 * TICK_MS; drawMs += 4) {
		const y = view.draw(7, 1, drawMs).posUm[1];
		assert.ok(y >= edgeRestUm - TOLERANCE_UM, `centre drawn at ${(y / 1e6).toFixed(4)} m at ${drawMs.toFixed(1)} ms; its edge rests at ${(edgeRestUm / 1e6).toFixed(4)} m`);
	}
});

run();
