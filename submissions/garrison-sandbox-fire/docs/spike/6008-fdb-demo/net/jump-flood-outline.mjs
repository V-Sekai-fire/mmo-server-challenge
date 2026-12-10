// The held-cube outline: a band of fixed screen width around each held cube, in its holder's color, drawn
// with a jump flood (Ben Golus, "The Quest for Very Wide Outlines", 2020).
// 1. mask: the held cubes, each in its holder's color, into a target the size of the screen;
// 2. seed: each mask pixel is its own nearest seed;
// 3. flood: each pass keeps, for each pixel, the nearest seed among its own and its eight neighbours' at
//    the step; the steps halve down to one pixel, starting at the outline's width, not the screen's;
// 4. composite: a pixel outside the mask, within the width of its seed, takes the seed's mask color.
// The per-pixel rules are GLSL in float scalars, which the reference flood here runs as JavaScript, so the
// gate (net/outline-gate.mjs) checks the text the GPU runs.

import { scalarGlslFunctions } from "./scalar-glsl.mjs";

export const OUTLINE_CSS_PIXELS = 3;
export const outlineWidthPixels = (renderPixelsPerCssPixel) => OUTLINE_CSS_PIXELS * renderPixelsPerCssPixel;

export const JUMP_FLOOD_OFFSETS = Object.freeze([[-1, -1], [0, -1], [1, -1], [-1, 0], [0, 0], [1, 0], [-1, 1], [0, 1], [1, 1]].map(Object.freeze));

// The largest power of two within the width, halving to one pixel, then one pixel again (JFA+1), which
// mends the few pixels a single pass of each step leaves with a seed that is not the nearest.
export function jumpFloodSteps(widthPixels) {
	const steps = [];
	for (let step = 2 ** Math.floor(Math.log2(Math.max(1, widthPixels))); step >= 1; step /= 2) steps.push(step);
	return [...steps, 1];
}

// A pixel centre at `seedDistance` from its seed's centre lies half a pixel nearer the mask's edge.
export const OUTLINE_FUNCTIONS = `
float jumpFloodDistance(float offsetX, float offsetY) {
	return sqrt(offsetX * offsetX + offsetY * offsetY);
}
float outlineCoverage(float seedDistance, float width) {
	float fromEdge = seedDistance - 0.5;
	return clamp(width + 0.5 - fromEdge, 0.0, 1.0);
}
`;
const rules = scalarGlslFunctions(OUTLINE_FUNCTIONS, ["jumpFloodDistance", "outlineCoverage"]);

// The reference flood over a grid: mask[y * width + x] nonzero is a seed. Each pixel keeps the offset to its
// seed, and takes a candidate only when it is strictly nearer, in the shader's order of offsets.
export function jumpFlood({ width, height, mask }, steps) {
	let offsetX = new Float64Array(width * height), offsetY = new Float64Array(width * height), found = Uint8Array.from(mask, (inside) => (inside ? 1 : 0));
	for (const step of steps) {
		const nextX = new Float64Array(offsetX.length), nextY = new Float64Array(offsetY.length), nextFound = new Uint8Array(found.length);
		for (let y = 0; y < height; y++) for (let x = 0; x < width; x++) {
			let best = Infinity;
			const index = y * width + x;
			for (const [across, up] of JUMP_FLOOD_OFFSETS) {
				const sampleX = x + across * step, sampleY = y + up * step;
				if (sampleX < 0 || sampleY < 0 || sampleX >= width || sampleY >= height) continue;
				const sample = sampleY * width + sampleX;
				if (!found[sample]) continue;
				const candidateX = across * step + offsetX[sample], candidateY = up * step + offsetY[sample];
				const distance = rules.jumpFloodDistance(candidateX, candidateY);
				if (distance < best) { best = distance; nextX[index] = candidateX; nextY[index] = candidateY; nextFound[index] = 1; }
			}
		}
		offsetX = nextX; offsetY = nextY; found = nextFound;
	}
	const distance = Float64Array.from(found, (seen, index) => (seen ? rules.jumpFloodDistance(offsetX[index], offsetY[index]) : Infinity));
	return { offsetX, offsetY, found, distance };
}

// The reference composite: each pixel's outline coverage, none on the mask.
export function outlineCoverage(shape, widthPixels) {
	const { distance } = jumpFlood(shape, jumpFloodSteps(widthPixels));
	return Float64Array.from(distance, (seed, index) => (shape.mask[index] || seed === Infinity ? 0 : rules.outlineCoverage(seed, widthPixels)));
}

// Seeds are stored as the offset from the pixel to its seed, small enough for a half float at any screen
// size. Where float targets are missing, each offset is a byte, which holds any width the page draws.
const SEED_STORAGE = `
uniform vec2 targetSize;
uniform vec4 region;
const float NO_SEED = 16384.0;
#ifdef PACKED_SEEDS
vec4 seedTexel(vec2 offset) { return offset.x >= NO_SEED ? vec4(0.0) : vec4((offset + 128.0) / 255.0, 0.0, 1.0); }
vec2 seedOffset(vec4 texel) { return texel.a < 0.5 ? vec2(NO_SEED) : floor(texel.rg * 255.0 + 0.5) - 128.0; }
#else
vec4 seedTexel(vec2 offset) { return vec4(offset, 0.0, 1.0); }
vec2 seedOffset(vec4 texel) { return texel.rg; }
#endif
vec2 floodSample(sampler2D seeds, vec2 pixel) {
	if (pixel.x < region.x || pixel.y < region.y || pixel.x >= region.z || pixel.y >= region.w) return vec2(NO_SEED);
	return seedOffset(texture2D(seeds, (pixel + 0.5) / targetSize));
}
`;

export const SEED_FRAGMENT = `
precision highp float;
uniform sampler2D mask;
${SEED_STORAGE}
void main(void) {
	vec2 pixel = floor(gl_FragCoord.xy);
	gl_FragColor = seedTexel(texture2D(mask, (pixel + 0.5) / targetSize).a > 0.5 ? vec2(0.0) : vec2(NO_SEED));
}
`;

// One sample per offset, written out from JUMP_FLOOD_OFFSETS, so the shader and the reference share them.
export function floodFragmentSource(packedSeeds) {
	const samples = JUMP_FLOOD_OFFSETS.map(([across, up]) => `
	jump = vec2(${across.toFixed(1)}, ${up.toFixed(1)}) * stepPixels;
	seed = floodSample(seeds, pixel + jump);
	if (seed.x < NO_SEED) {
		candidate = jump + seed;
		candidateDistance = jumpFloodDistance(candidate.x, candidate.y);
		if (candidateDistance < best) { best = candidateDistance; nearest = candidate; }
	}`).join("");
	return `${packedSeeds ? "#define PACKED_SEEDS\n" : ""}precision highp float;
uniform sampler2D seeds;
uniform float stepPixels;
${SEED_STORAGE}
${OUTLINE_FUNCTIONS}
void main(void) {
	vec2 pixel = floor(gl_FragCoord.xy);
	vec2 jump;
	vec2 seed;
	vec2 candidate;
	float candidateDistance;
	float best = 1e30;
	vec2 nearest = vec2(NO_SEED);${samples}
	gl_FragColor = seedTexel(nearest);
}
`;
}

export function compositeFragmentSource(packedSeeds) {
	return `${packedSeeds ? "#define PACKED_SEEDS\n" : ""}precision highp float;
uniform sampler2D seeds;
uniform sampler2D mask;
uniform float widthPixels;
${SEED_STORAGE}
${OUTLINE_FUNCTIONS}
void main(void) {
	vec2 pixel = floor(gl_FragCoord.xy);
	if (texture2D(mask, (pixel + 0.5) / targetSize).a > 0.5) discard;
	vec2 seed = floodSample(seeds, pixel);
	if (seed.x >= NO_SEED) discard;
	float coverage = outlineCoverage(jumpFloodDistance(seed.x, seed.y), widthPixels);
	if (coverage <= 0.0) discard;
	gl_FragColor = vec4(texture2D(mask, (pixel + seed + 0.5) / targetSize).rgb, coverage);
}
`;
}

const MASK_VERTEX = `
precision highp float;
attribute vec3 position;
uniform mat4 worldViewProjection;
void main(void) { gl_Position = worldViewProjection * vec4(position, 1.0); }
`;
const MASK_FRAGMENT = `
precision highp float;
uniform vec3 holderColor;
void main(void) { gl_FragColor = vec4(holderColor, 1.0); }
`;

// Outlines the marked meshes in the page's view; immersive VR draws no outline. With
// nothing marked, nothing is drawn.
export function jumpFloodOutlineRenderer(BABYLON, scene, { renderPixelsPerCssPixel }) {
	const engine = scene.getEngine(), caps = engine.getCaps();
	const marked = new Map();
	const halfFloatExact = () => Math.max(engine.getRenderWidth(), engine.getRenderHeight()) <= 2048;
	const seedType = caps.textureFloatRender ? BABYLON.Constants.TEXTURETYPE_FLOAT
		: caps.textureHalfFloatRender ? BABYLON.Constants.TEXTURETYPE_HALF_FLOAT : null;
	const packedSeeds = seedType === null;

	const maskMaterial = new BABYLON.ShaderMaterial("outlineMask", scene, { vertexSource: MASK_VERTEX, fragmentSource: MASK_FRAGMENT },
		{ attributes: ["position"], uniforms: ["worldViewProjection", "holderColor"] });
	maskMaterial.backFaceCulling = true;
	maskMaterial.onBindObservable.add((mesh) => maskMaterial.getEffect()?.setColor3("holderColor", marked.get(mesh) ?? BABYLON.Color3.Black()));
	const mask = new BABYLON.RenderTargetTexture("outlineMask", { width: 1, height: 1 }, scene, { generateMipMaps: false, generateDepthBuffer: true });
	mask.clearColor = new BABYLON.Color4(0, 0, 0, 0);
	mask.renderList = [];
	mask.updateSamplingMode(BABYLON.Texture.NEAREST_SAMPLINGMODE);

	const effectRenderer = new BABYLON.EffectRenderer(engine);
	const wrapper = (name, fragmentShader, uniforms, samplers) => new BABYLON.EffectWrapper({ engine, name, fragmentShader, uniformNames: ["targetSize", "region", ...uniforms], samplerNames: samplers });
	const seedPass = wrapper("outlineSeed", packedSeeds ? `#define PACKED_SEEDS\n${SEED_FRAGMENT}` : SEED_FRAGMENT, [], ["mask"]);
	const floodPass = wrapper("outlineFlood", floodFragmentSource(packedSeeds), ["stepPixels"], ["seeds"]);
	const compositePass = wrapper("outlineComposite", compositeFragmentSource(packedSeeds), ["widthPixels"], ["seeds", "mask"]);
	let seedTargets = [], seedTextures = [], size = { width: 0, height: 0 };

	function fitTargets(width, height) {
		if (size.width === width && size.height === height) return;
		size = { width, height };
		mask.resize({ width, height });
		for (const target of seedTargets) target.dispose();
		const type = seedType === BABYLON.Constants.TEXTURETYPE_HALF_FLOAT && !halfFloatExact() ? BABYLON.Constants.TEXTURETYPE_FLOAT : seedType;
		seedTargets = [0, 1].map(() => engine.createRenderTargetTexture({ width, height }, {
			generateMipMaps: false, generateDepthBuffer: false, samplingMode: BABYLON.Texture.NEAREST_SAMPLINGMODE,
			type: type ?? BABYLON.Constants.TEXTURETYPE_UNSIGNED_BYTE, format: type === null ? BABYLON.Constants.TEXTUREFORMAT_RGBA : BABYLON.Constants.TEXTUREFORMAT_RG,
		}));
		seedTextures = seedTargets.map((target) => new BABYLON.ThinTexture(target.texture));
	}

	const immersive = () => (scene.activeCamera?.rigCameras.length ?? 0) > 0;

	// The passes draw only the pixels the outline can reach: the marked meshes' screen bounds, widened by the
	// outline. A pass reads no seed from outside them, as the reference flood reads none from past its grid.
	const corner = new BABYLON.Vector3();
	function outlineRegion(width, height, widthPixels) {
		const viewport = scene.activeCamera.viewport.toGlobal(width, height), transform = scene.getTransformMatrix();
		let left = Infinity, bottom = Infinity, right = -Infinity, top = -Infinity;
		for (const mesh of marked.keys()) {
			if (!mesh.isVisible) continue;
			for (const point of mesh.getBoundingInfo().boundingBox.vectorsWorld) {
				BABYLON.Vector3.ProjectToRef(point, BABYLON.Matrix.IdentityReadOnly, transform, viewport, corner);
				if (corner.z < 0 || corner.z > 1) return { x: 0, y: 0, width, height };
				left = Math.min(left, corner.x); right = Math.max(right, corner.x);
				bottom = Math.min(bottom, height - corner.y); top = Math.max(top, height - corner.y);
			}
		}
		if (left === Infinity) return null;
		const margin = Math.ceil(widthPixels) + 2;
		const x = Math.max(0, Math.floor(left) - margin), y = Math.max(0, Math.floor(bottom) - margin);
		const regionWidth = Math.min(width, Math.ceil(right) + margin) - x, regionHeight = Math.min(height, Math.ceil(top) + margin) - y;
		return regionWidth > 0 && regionHeight > 0 ? { x, y, width: regionWidth, height: regionHeight } : null;
	}

	const ready = () => maskMaterial.isReady() && seedPass.isReady() && floodPass.isReady() && compositePass.isReady();
	scene.onAfterRenderObservable.add(() => {
		if (marked.size === 0 || immersive() || !ready()) return;
		const width = engine.getRenderWidth(), height = engine.getRenderHeight();
		fitTargets(width, height);
		const widthPixels = outlineWidthPixels(renderPixelsPerCssPixel());
		const drawn = outlineRegion(width, height, widthPixels);
		if (!drawn) return;
		engine.enableScissor(drawn.x, drawn.y, drawn.width, drawn.height);
		mask.render();
		const targetSize = (effect) => {
			effect.setFloat2("targetSize", width, height);
			effect.setFloat4("region", drawn.x, drawn.y, drawn.x + drawn.width, drawn.y + drawn.height);
		};
		seedPass.onApplyObservable.addOnce(() => { targetSize(seedPass.effect); seedPass.effect.setTexture("mask", mask); });
		effectRenderer.render(seedPass, seedTargets[0]);
		let from = 0;
		for (const step of jumpFloodSteps(widthPixels)) {
			floodPass.onApplyObservable.addOnce(() => {
				targetSize(floodPass.effect);
				floodPass.effect.setFloat("stepPixels", step);
				floodPass.effect.setTexture("seeds", seedTextures[from]);
			});
			effectRenderer.render(floodPass, seedTargets[1 - from]);
			from = 1 - from;
		}
		compositePass.onApplyObservable.addOnce(() => {
			targetSize(compositePass.effect);
			compositePass.effect.setFloat("widthPixels", widthPixels);
			compositePass.effect.setTexture("seeds", seedTextures[from]);
			compositePass.effect.setTexture("mask", mask);
		});
		engine.setAlphaMode(BABYLON.Constants.ALPHA_COMBINE);
		effectRenderer.render(compositePass);
		engine.setAlphaMode(BABYLON.Constants.ALPHA_DISABLE);
		engine.disableScissor();
	});

	return {
		mark(mesh, color) {
			marked.set(mesh, color);
			if (!mask.renderList.includes(mesh)) { mask.renderList.push(mesh); mask.setMaterialForRendering(mesh, maskMaterial); }
		},
		unmark(mesh) {
			if (!marked.delete(mesh)) return;
			mask.renderList.splice(mask.renderList.indexOf(mesh), 1);
		},
	};
}
