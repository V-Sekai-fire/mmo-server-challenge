// The page's view of the STATE feed: each cube's track, when its last sample arrived, and how it is drawn
// (net/blend.mjs). Poses are { posUm, quat } in the wire frame; the page changes basis only to render.

import { DrawnCube, FreezeMeter } from "./blend.mjs";
import { SandboxState } from "./reconcile.mjs";
import { SampleClock } from "./sample-clock.mjs";

// The world guest rests a cube a fraction of a millimetre into the floor; within this slop a cube at rest
// stays where its sample puts it.
const CONTACT_SLOP_UM = 500;

// The pose raised, if need be, so the lowest corner of a box of half-size halfExtentUm is not below the
// floor at y = 0. A corner's height below the centre is the half-size times the sum of |row y| of the
// rotation matrix.
export function aboveFloor(pose, halfExtentUm) {
	const { x, y, z, w } = pose.quat;
	const depthOfLowestCorner = halfExtentUm * (Math.abs(2 * (x * y + w * z)) + Math.abs(1 - 2 * (x * x + z * z)) + Math.abs(2 * (y * z - w * x)));
	const lowestCentreUm = depthOfLowestCorner - CONTACT_SLOP_UM;
	if (pose.posUm[1] >= lowestCentreUm) return pose;
	return { ...pose, posUm: [pose.posUm[0], lowestCentreUm, pose.posUm[2]] };
}

export class FeedView {
	// contactHalfExtentUm: the half-size of the world's cubes, to hold them above the floor; none holds no floor.
	constructor({ tickMs, deltaFailTicks, contactHalfExtentUm }) {
		this.feed = new SandboxState();
		this.sampleClock = new SampleClock();
		this.meter = new FreezeMeter();
		this.drawnCubes = new Map();
		this.tickMs = tickMs;
		this.deltaFailTicks = deltaFailTicks;
		this.contactHalfExtentUm = contactHalfExtentUm;
	}

	onFloor(pose) { return this.contactHalfExtentUm ? aboveFloor(pose, this.contactHalfExtentUm) : pose; }

	drawnCube(zone, gid) {
		const key = SandboxState.key(zone, gid);
		let drawnCube = this.drawnCubes.get(key);
		if (!drawnCube) {
			drawnCube = new DrawnCube();
			this.drawnCubes.set(key, drawnCube);
		}
		return drawnCube;
	}

	/** The pose the cube's last sample predicts for `nowMs`, or undefined before its first sample. */
	predicted(zone, gid, nowMs) {
		const track = this.feed.get(zone, gid);
		if (!track?.seen) return undefined;
		const { posUm, quat } = track.predict(this.sampleClock.lagTicks(zone, gid, nowMs, this.tickMs));
		return this.onFloor({ posUm, quat });
	}

	// Takes a STATE sample; false when it is stale. Unless the page draws the cube itself, the correction it
	// makes starts to fade, measured against the pose the previous sample predicts for the same instant.
	receive(packet, nowMs, drawnByPage = false) {
		const { subIndex: zone, gid } = packet;
		const drawnCube = this.drawnCube(zone, gid);
		const track = this.feed.get(zone, gid);
		const before = !drawnByPage && drawnCube.lastDrawn
			? { pose: this.predicted(zone, gid, nowMs), speedUmPerTick: track.velocityUmPerTick(), epoch: track.epoch } : null;
		if (!this.feed.ingest(packet, nowMs)) return false;
		this.sampleClock.record(zone, gid, nowMs);
		if (before) {
			drawnCube.correct(before.pose, this.predicted(zone, gid, nowMs), nowMs, {
				zone, meter: this.meter, deltaTicks: this.deltaFailTicks, speedUmPerTick: before.speedUmPerTick,
				restarted: this.feed.get(zone, gid).epoch !== before.epoch,
			});
		}
		return true;
	}

	/** Where to draw the cube at `nowMs`, or undefined before its first sample. */
	draw(zone, gid, nowMs) {
		const target = this.predicted(zone, gid, nowMs);
		// The fade of a correction can carry the cube below the floor too, so the drawn pose is held as well.
		return target && this.onFloor(this.drawnCube(zone, gid).draw(target, nowMs));
	}

	handOver(zone, gid, pose) { this.drawnCube(zone, gid).handOver(pose); }

	// The session came back: every cube fades from where the frozen scene drew it, uncounted.
	handOverAll() { for (const drawnCube of this.drawnCubes.values()) drawnCube.handOver(); }

	forgetTicks(zone) { this.feed.forgetTicks(zone); }
}
