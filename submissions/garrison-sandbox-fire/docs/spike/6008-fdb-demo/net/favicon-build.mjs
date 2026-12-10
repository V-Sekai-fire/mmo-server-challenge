// Builds the favicon from one geometry: favicon.json (Lottie, drawn into the tab by net/favicon.mjs) and
// favicon.svg (its first frame, for loads without script). The V-Sekai-fire mascot in her winter kimono,
// her eyes closed and smiling, a hidama (火玉, a ball of light) floating above her ear. Colours are her character roles
// (mascot.character.json) and house tokens (tokens.css) only.
// Run: node net/favicon-build.mjs   (the favicon gate fails when the committed files differ from its output)

import fs from "node:fs";

const read = (path) => fs.readFileSync(new URL(path, import.meta.url), "utf8");
// The first value of each token: the light scheme (paper and ink); the dark scheme's overrides come later.
const tokens = {};
for (const m of read("../tokens.css").matchAll(/--([a-z-]+):\s*(#[0-9a-f]{6})/gi)) tokens[m[1]] ??= m[2].toLowerCase();
const mascot = JSON.parse(read("../mascot.character.json"));
// "mascot.<role>" names one of her character roles; any other name is a house token.
const color = (name) => {
	const value = name.startsWith("mascot.") ? mascot[name.slice(7)] : tokens[name];
	if (value === undefined) throw new Error(`no colour ${name}`);
	return value.toLowerCase();
};

const FRAME_RATE = 24;
const LOOP_FRAMES = 48; // 2 s
const eased = { i: { x: [0.42], y: [1] }, o: { x: [0.58], y: [0] } };

// Paths as [x, y, inX, inY, outX, outY] per vertex, tangents relative (Lottie's form), about the part's point.
const corner = (x, y) => [x, y, 0, 0, 0, 0];
const mirror = (vertices) => vertices.map(([x, y, ix, iy, ox, oy]) => [-x, y, -ix, iy, -ox, oy]).reverse().map(([x, y, ix, iy, ox, oy]) => [x, y, ox, oy, ix, iy]);
// A rounded fox ear about its base, leaning out to the left.
const EAR = [corner(-5.5, 0.5), [-2.6, -10.2, -0.6, 1.4, 0.8, -0.4], corner(3.5, -2.5)];
const EAR_INNER = [corner(-3.6, -0.6), [-2.3, -7.4, -0.3, 1, 0.5, -0.2], corner(1.6, -2.6)];
const HAIR_BACK = [
	[2.2, 26, 0, 0, -0.8, -10], [16, 4.2, -9.5, 0, 9.5, 0], [29.8, 26, 0.8, -10, 0, 0],
	[25.5, 28.5, 1.5, 0, -2, 0], [16, 27, 3, 0, -3, 0], [6.5, 28.5, 2, 0, -1.5, 0],
];
// The lowest point of a lock of the bangs, rounded: level tangents on each side.
const scallop = (x, y) => [x, y, 1.1, 0, -1.1, 0];
const BANGS = [
	[5.2, 17, 0, 0, 0, -6.8], [16, 6.2, -6.4, 0, 6.4, 0], [26.8, 17, 0, -6.8, 0, 0],
	corner(23.6, 14.2), scallop(21.3, 15.6), corner(19, 13.6), scallop(16, 15.2), corner(13, 13.6), scallop(10.7, 15.6), corner(8.4, 14.2),
];
// Her shoulders under the kimono: sloping down and out from her neck.
const SHOULDERS = [[-4.4, 0, 0, 0, -3, 0], [-10, 5, 0, -2.6, 0, 0], [10, 5, 0, 0, 0, -2.6], [4.4, 0, 3, 0, 0, 0]];
// A stylized maple leaf after the flag of Canada's, about its centre: eleven points (a top lobe and two
// side lobes with their spurs, two small lower lobes), the notches between them rounded, and a short stem.
const MAPLE_LEAF = [[0, -3.05, 0, 0, 0, 0], [0.42, -1.85, -0.22, -0.17, 0.22, 0.17], [1.1, -2.2, 0, 0, 0, 0], [0.8, -0.95, -0.24, -0.14, 0.24, 0.14], [1.8, -1.8, 0, 0, 0, 0], [1.85, -1.2, -0.27, -0.08, 0.27, 0.08], [2.95, -1.45, 0, 0, 0, 0], [2.3, -0.45, 0.04, -0.28, -0.04, 0.28], [2.75, -0.1, 0, 0, 0, 0], [1.2, 0.85, 0.19, -0.21, -0.19, 0.21], [1.35, 1.45, 0, 0, 0, 0], [0.28, 1.05, 0.27, 0.07, -0.27, -0.07], [-0.28, 1.05, 0.27, -0.07, -0.27, 0.07], [-1.35, 1.45, 0, 0, 0, 0], [-1.2, 0.85, 0.19, 0.21, -0.19, -0.21], [-2.75, -0.1, 0, 0, 0, 0], [-2.3, -0.45, 0.04, 0.28, -0.04, -0.28], [-2.95, -1.45, 0, 0, 0, 0], [-1.85, -1.2, -0.27, 0.08, 0.27, -0.08], [-1.8, -1.8, 0, 0, 0, 0], [-0.8, -0.95, -0.24, 0.14, 0.24, -0.14], [-1.1, -2.2, 0, 0, 0, 0], [-0.42, -1.85, -0.22, 0.17, 0.22, -0.17]];
const MAPLE_STEM = [[0, 0.9, 0, 0, 0, 0], [0.15, 2.7, 0, 0, 0, 0]];
const CLOSED_EYE = [[-2.1, 0.7, 0, 0, 0.9, -2.2], [2.1, 0.7, -0.9, -2.2, 0, 0]];

// Read at 16 to 32 px: few parts, big features, a thick outline, dark hair against a light face.
const OUTLINE = 1.4;
const PARTS = [
	// Her hair ornament: a maple leaf.
	{ name: "ornament-leaf", kind: "path", color: "mascot.accessory", at: [22.8, 12.8], vertices: MAPLE_LEAF, scale: 165, angle: -15, outline: 0.42 },
	{ name: "ornament-stem", kind: "line", color: "mascot.shadow", at: [22.8, 12.8], vertices: MAPLE_STEM, scale: 165, angle: -15, width: 0.5 },
	// A hidama (火玉, a ball of light) floats above her right ear, bobbing and pulsing.
	{ name: "hidama", kind: "ellipse", color: "color-card", at: [27.6, 4.4], size: [4.6, 4.6], outline: 1, flicker: true, bob: [[0, -0.8], [24, 0.8], [48, -0.8]] },
	{ name: "eye-left", kind: "line", color: "mascot.shadow", at: [11, 20.4], vertices: CLOSED_EYE, width: 2.2 },
	{ name: "eye-right", kind: "line", color: "mascot.shadow", at: [21, 20.4], vertices: CLOSED_EYE, width: 2.2 },
	{ name: "blush-left", kind: "ellipse", color: "mascot.hair-base", at: [9.6, 24], size: [4, 2.4], opacity: [90, 90] },
	{ name: "blush-right", kind: "ellipse", color: "mascot.hair-base", at: [22.4, 24], size: [4, 2.4], opacity: [90, 90] },
	{ name: "bangs", kind: "path", color: "mascot.hair-base", at: [0, 0], vertices: BANGS },
	{ name: "face", kind: "ellipse", color: "mascot.skin", at: [16, 19.6], size: [22, 18.5] },
	{ name: "kimono", kind: "path", color: "mascot.garment-primary", at: [16, 27.6], vertices: SHOULDERS, outline: OUTLINE },
	{ name: "hair-back", kind: "path", color: "mascot.hair-base", at: [0, 0], vertices: HAIR_BACK, outline: OUTLINE },
	{ name: "ear-left-inner", kind: "path", color: "mascot.hair-mist", at: [8.4, 12], vertices: EAR_INNER, scale: 108, twitch: -1 },
	{ name: "ear-right-inner", kind: "path", color: "mascot.hair-mist", at: [23.6, 12], vertices: mirror(EAR_INNER), scale: 108, twitch: 1 },
	{ name: "ear-left", kind: "path", color: "mascot.hair-base", at: [8.4, 12], vertices: EAR, scale: 108, twitch: -1, outline: OUTLINE },
	{ name: "ear-right", kind: "path", color: "mascot.hair-base", at: [23.6, 12], vertices: mirror(EAR), scale: 108, twitch: 1, outline: OUTLINE },
];
// A sticker rim: a light copy of her silhouette behind her, so the dark outline still has an edge on a dark
// tab strip. On a light strip it vanishes into the strip.
const RIM = 2.4;
// The whole drawing at 86% about the centre, so that her rim stays inside the icon: an edge cut off at
// the icon's border reads as a bleed on a dark strip.
const FIT = 0.84;
const FRAME_PARENT = 1000;
const SILHOUETTE = ["hidama", "kimono", "hair-back", "ear-left", "ear-right"];
PARTS.push(
	...PARTS.filter((part) => SILHOUETTE.includes(part.name)).map((part) => ({
		...part,
		name: `${part.name}-rim`,
		color: "color-card",
		outline: (part.outline ?? 0) + RIM,
		outlineColor: "color-card",
		opacity: undefined,
	})),
);

const fixed = (k) => ({ a: 0, k });
const keyed = (frames) => ({
	a: 1,
	k: frames.map(([t, s], index) => ({ t, s, ...(index < frames.length - 1 ? eased : {}) })),
});
const rgba = (hex) => [1, 3, 5].map((i) => Math.round((parseInt(hex.slice(i, i + 2), 16) / 255) * 10000) / 10000).concat(1);

function shapeOf(part) {
	switch (part.kind) {
		case "ellipse":
			return { ty: "el", p: fixed([0, 0]), s: fixed(part.size), d: 1 };
		case "path":
		case "line":
			return {
				ty: "sh",
				ks: fixed({
					c: part.kind === "path",
					v: part.vertices.map((v) => [v[0], v[1]]),
					i: part.vertices.map((v) => [v[2], v[3]]),
					o: part.vertices.map((v) => [v[4], v[5]]),
				}),
			};
	}
	throw new Error(part.kind);
}

function layerOf(part, index) {
	const base = part.scale ?? 100;
	const scale = part.flicker
		? keyed([[0, [base, base, 100]], [12, [base * 1.12, base * 1.12, 100]], [24, [base * 0.92, base * 0.92, 100]], [36, [base * 1.06, base * 1.06, 100]], [48, [base, base, 100]]])
		: fixed([base, base, 100]);
	const opacity = part.opacity ? keyed([[0, [part.opacity[0]]], [24, [part.opacity[1]]], [48, [part.opacity[0]]]]) : fixed(100);
	const position = part.bob
		? keyed(part.bob.map(([t, dy]) => [t, [part.at[0], part.at[1] + dy, 0]]))
		: fixed([...part.at, 0]);
	// An ear twitches outward once a loop, about its base.
	const rotation = part.twitch
		? keyed([[0, [0]], [30, [0]], [33, [part.twitch * 14]], [37, [0]], [48, [0]]])
		: fixed(part.angle ?? 0);
	const paint = part.kind === "line"
		? { ty: "st", c: fixed(rgba(color(part.color))), o: fixed(100), w: fixed(part.width), lc: 2, lj: 2 }
		: { ty: "fl", c: fixed(rgba(color(part.color))), o: fixed(100), r: 1 };
	return {
		ddd: 0, ind: index + 1, ty: 4, nm: part.name, sr: 1, ip: 0, op: LOOP_FRAMES, st: 0, bm: 0, parent: FRAME_PARENT,
		ks: { o: opacity, r: rotation, p: position, a: fixed([0, 0, 0]), s: scale },
		shapes: [{
			ty: "gr", nm: part.name,
			it: [shapeOf(part), ...(part.outline ? [{ ty: "st", c: fixed(rgba(color(part.outlineColor ?? "mascot.shadow"))), o: fixed(100), w: fixed(part.outline), lc: 2, lj: 2 }] : []), paint,
				{ ty: "tr", p: fixed([0, 0]), a: fixed([0, 0]), s: fixed([100, 100]), r: fixed(0), o: fixed(100), sk: fixed(0), sa: fixed(0) }],
		}],
	};
}

// Frame 0 of a part, turned by its fixed angle about its point.
function svgOf(part) {
	const shape = shapeSvgOf(part);
	return part.angle ? `<g transform="rotate(${part.angle} ${part.at[0]} ${part.at[1]})">${shape}</g>` : shape;
}

// A part's shape. Its strokes scale with it, as a Lottie layer's scale scales its strokes.
function shapeSvgOf(part) {
	const fill = color(part.color);
	const opacity = part.opacity ? ` fill-opacity="${part.opacity[0] / 100}"` : "";
	const k = (part.scale ?? 100) / 100;
	const line = part.outline ? ` stroke="${color(part.outlineColor ?? "mascot.shadow")}" stroke-width="${+(part.outline * k).toFixed(3)}" stroke-linejoin="round"` : "";
	const x = part.at[0];
	const y = part.at[1] + (part.bob ? part.bob[0][1] : 0);
	switch (part.kind) {
		case "ellipse":
			return `<ellipse cx="${x}" cy="${y}" rx="${(part.size[0] / 2) * k}" ry="${(part.size[1] / 2) * k}" fill="${fill}"${opacity}${line}/>`;
		case "path":
		case "line": {
			const v = part.vertices;
			const closed = part.kind === "path";
			const p = (n) => `${+(x + n[0] * k).toFixed(3)} ${+(y + n[1] * k).toFixed(3)}`;
			let d = `M${p(v[0])}`;
			for (let i = 0; i < (closed ? v.length : v.length - 1); i++) {
				const a = v[i];
				const b = v[(i + 1) % v.length];
				d += ` C${p([a[0] + a[4], a[1] + a[5]])} ${p([b[0] + b[2], b[1] + b[3]])} ${p(b)}`;
			}
			return closed
				? `<path d="${d} Z" fill="${fill}"${opacity}${line}/>`
				: `<path d="${d}" fill="none" stroke="${fill}" stroke-width="${+(part.width * k).toFixed(3)}" stroke-linecap="round"${part.opacity ? ` stroke-opacity="${part.opacity[0] / 100}"` : ""}/>`;
		}
	}
	throw new Error(part.kind);
}

export function build() {
	const animation = {
		v: "5.12.2", fr: FRAME_RATE, ip: 0, op: LOOP_FRAMES, w: 32, h: 32, nm: "hidama favicon", ddd: 0, assets: [],
		layers: [
			...PARTS.map(layerOf),
			{
				ddd: 0, ind: FRAME_PARENT, ty: 3, nm: "fit", sr: 1, ip: 0, op: LOOP_FRAMES, st: 0, bm: 0,
				ks: { o: fixed(100), r: fixed(0), p: fixed([16, 16, 0]), a: fixed([16, 16, 0]), s: fixed([FIT * 100, FIT * 100, 100]) },
			},
		],
	};
	const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32">\n<g transform="translate(16 16) scale(${FIT}) translate(-16 -16)">\n${[...PARTS].reverse().map(svgOf).join("\n")}\n</g>\n</svg>\n`;
	return { json: JSON.stringify(animation) + "\n", svg };
}

if (import.meta.url === `file://${process.argv[1]}`) {
	const { json, svg } = build();
	fs.writeFileSync(new URL("../favicon.json", import.meta.url), json);
	fs.writeFileSync(new URL("../favicon.svg", import.meta.url), svg);
}
