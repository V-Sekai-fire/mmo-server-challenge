// Immersive VR without a headset, for the gates: Babylon's own XR camera fed two eyes by a stand-in session,
// as a headset gives them: each eye with its own pose, its own off-centre projection (column-major, looking
// down -z) and its half of the framebuffer.

export const EYE_FRUSTUMS = Object.freeze([[-1.1, 0.9, -1, 1.05], [-0.9, 1.1, -1, 1.05]]);

export function eyeProjection(left, right, bottom, top) {
	const near = 0.1, far = 100;
	return Float32Array.from([2 / (right - left), 0, 0, 0, 0, 2 / (top - bottom), 0, 0,
		(right + left) / (right - left), (top + bottom) / (top - bottom), -(far + near) / (far - near), -1, 0, 0, (-2 * far * near) / (far - near), 0]);
}

export function standInSession(BABYLON) {
	const down = { x: Math.sin(-0.15), y: 0, z: 0, w: Math.cos(-0.15) };
	const eye = (side, x, projection) => ({ eye: side, transform: { position: { x, y: 1.6, z: 2 }, orientation: down }, projectionMatrix: projection });
	const pose = { emulatedPosition: false, transform: { position: { x: 0, y: 1.6, z: 2 }, orientation: down },
		views: [eye("left", -0.032, eyeProjection(...EYE_FRUSTUMS[0])), eye("right", 0.032, eyeProjection(...EYE_FRUSTUMS[1]))] };
	return {
		onXRSessionInit: new BABYLON.Observable(), onXRFrameObservable: new BABYLON.Observable(), onWorldScaleFactorChangedObservable: new BABYLON.Observable(),
		worldScalingFactor: 1, referenceSpace: {}, currentFrame: { getViewerPose: () => pose },
		updateRenderState() {}, getRenderTargetTextureForView: () => null,
		trySetViewportForView(viewport, view) { viewport.x = view.eye === "left" ? 0 : 0.5; viewport.y = 0; viewport.width = 0.5; viewport.height = 1; return true; },
	};
}
