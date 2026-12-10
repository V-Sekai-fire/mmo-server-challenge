// The plane a pointer drag moves a grabbed cube in: through the point the pointer grabbed, facing the camera. The hand
// starts exactly at the cube, so a grab moves nothing (hidama-netphysd#94: a fixed plane at y = 1.2 m put the hand
// about 2 m from a cube on the ground, and the authority drove the cube there through its neighbours). Moving the
// pointer up lifts the cube, and a plane that faces the camera is never grazed, so one pixel stays a small move.
// Plain [x, y, z] arrays in the page's (Babylon) frame.

const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
const scale = (a, k) => [a[0] * k, a[1] * k, a[2] * k];

// A drag from a grab: the pointer met the cube at `grabPoint` while the cube was at `cubePosition`.
export function startDrag(cubePosition, grabPoint, cameraForward) {
	const length = Math.sqrt(dot(cameraForward, cameraForward));
	return { point: [...grabPoint], normal: scale(cameraForward, 1 / length), offset: sub(cubePosition, grabPoint) };
}

// The hand for a pointer ray: where it meets the drag's plane, plus the cube's offset from the grabbed point. Null
// when the ray runs along the plane or away from it.
export function handFor(drag, origin, direction) {
	const facing = dot(drag.normal, direction);
	if (Math.abs(facing) < 1e-9) return null;
	const distance = dot(drag.normal, sub(drag.point, origin)) / facing;
	return distance > 0 ? add(add(origin, scale(direction, distance)), drag.offset) : null;
}
