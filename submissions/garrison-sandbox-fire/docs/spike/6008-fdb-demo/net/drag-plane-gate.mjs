// Gates for the drag plane (net/drag-plane.mjs). A grab must move nothing: the hand starts at the cube to well under
// a hair's width. The old fixed plane at y = 1.2 m is each check's planted control and must fail it.
// Run: node net/drag-plane-gate.mjs

import assert from "node:assert/strict";
import { suite } from "./check.mjs";
import { startDrag, handFor } from "./drag-plane.mjs";

const { test, run } = suite("drag plane gate");

const HAIR_METRES = 1e-6; // 1 µm, far under a hair (about 70 µm)
const norm = (a) => Math.hypot(...a);
const unit = (a) => a.map((value) => value / norm(a));
const distance = (a, b) => norm(a.map((value, axis) => value - b[axis]));

// The page before this gate: the hand where the ray meets y = 1.2 m.
const fixedPlaneHand = (origin, direction) => {
	const t = (1.2 - origin[1]) / direction[1];
	return t > 0 ? origin.map((value, axis) => value + direction[axis] * t) : null;
};

// Seeded cameras looking down at cubes on the ground, and the point where the pointer grabs each cube.
function* grabs(count) {
	let seed = 12345;
	const random = () => ((seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648);
	for (let k = 0; k < count; k++) {
		const cube = [random() * 8 - 4, 0.1, random() * 8 - 4];
		const camera = [random() * 4 - 2, 1.5 + random() * 3, 6 + random() * 4];
		const grabPoint = cube.map((value, axis) => value + (random() - 0.5) * 0.2 * (axis === 1 ? 1 : 0.9));
		const forward = unit([-camera[0] * 0.3, 1.0 - camera[1], -camera[2]]); // roughly at the ground's centre
		yield { cube, camera, grabPoint, forward, ray: unit(grabPoint.map((value, axis) => value - camera[axis])) };
	}
}

const handStartsAtCube = (handAt) => {
	for (const g of grabs(64)) {
		const hand = handAt(g);
		assert.ok(hand && distance(hand, g.cube) <= HAIR_METRES, `the grab moved the hand ${hand ? distance(hand, g.cube) : "?"} m from the cube`);
	}
};

test("a grab puts the hand at the cube, to 1 µm", () => {
	handStartsAtCube((g) => handFor(startDrag(g.cube, g.grabPoint, g.forward), g.camera, g.ray));
});

test("planted: the fixed plane at y = 1.2 m fails that check", () => {
	assert.throws(() => handStartsAtCube((g) => fixedPlaneHand(g.camera, g.ray)), /moved the hand/);
});

test("moving the pointer up lifts the cube", () => {
	for (const g of grabs(64)) {
		const drag = startDrag(g.cube, g.grabPoint, g.forward);
		const up = unit([g.ray[0], g.ray[1] + 0.01, g.ray[2]]);
		assert.ok(handFor(drag, g.camera, up)[1] > g.cube[1], "an upward pointer move did not lift the cube");
	}
});

// One pixel is about 1 mrad; a camera-facing plane through the grab moves the hand about that times the distance.
const pixelStaysSmall = (handAt) => {
	for (const g of grabs(64)) {
		const before = handAt(g, g.ray);
		const after = handAt(g, unit([g.ray[0], g.ray[1] + 0.001, g.ray[2]]));
		const reach = distance(g.camera, g.grabPoint) * 0.001;
		assert.ok(before && after && distance(before, after) <= 1.5 * reach,
			`one pixel moved the hand ${before && after ? distance(before, after).toFixed(4) : "?"} m, more than 1.5 x ${reach.toFixed(4)} m`);
	}
};

test("one pixel of pointer moves the hand about a pixel's width at the cube", () => {
	pixelStaysSmall((g, ray) => handFor(startDrag(g.cube, g.grabPoint, g.forward), g.camera, ray));
});

test("planted: the fixed plane fails that check (it grazes toward the horizon)", () => {
	assert.throws(() => pixelStaysSmall((g, ray) => fixedPlaneHand(g.camera, ray)), /one pixel moved the hand/);
});

run();
