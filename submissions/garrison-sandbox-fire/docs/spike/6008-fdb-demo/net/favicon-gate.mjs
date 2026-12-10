// Gates for the page's favicon: a Lottie animation (favicon.json) drawn into the tab icon by
// net/favicon.mjs, and its first frame as a static favicon.svg for loads without script. Both are built by
// net/favicon-build.mjs and must equal its output. Every colour must be a house token from tokens.css or one
// of the mascot's character roles (mascot.character.json), so the icon follows the design system. A planted
// colour that is neither, and a planted edit of the built files, must fail.
// Run: node net/favicon-gate.mjs

import assert from "node:assert/strict";
import fs from "node:fs";
import { build } from "./favicon-build.mjs";
import { suite } from "./check.mjs";

const { test, run } = suite("favicon gate");

const read = (path) => fs.readFileSync(new URL(path, import.meta.url), "utf8");
const tokens = new Set([...read("../tokens.css").matchAll(/#[0-9a-f]{6}\b/gi)].map((m) => m[0].toLowerCase()));
const roles = new Set(
	Object.entries(JSON.parse(read("../mascot.character.json")))
		.filter(([name]) => !name.startsWith("$"))
		.map(([, value]) => value.toLowerCase()),
);
const hex = (rgba) =>
	"#" + rgba.slice(0, 3).map((c) => Math.round(c * 255).toString(16).padStart(2, "0")).join("");

function lottieColors(animation) {
	const colors = [];
	const walk = (node) => {
		if (Array.isArray(node)) return node.forEach(walk);
		if (node === null || typeof node !== "object") return;
		if ((node.ty === "fl" || node.ty === "st") && node.c) colors.push(hex(node.c.k));
		Object.values(node).forEach(walk);
	};
	walk(animation.layers);
	return colors;
}
const svgColors = (svg) => [...svg.matchAll(/(?:fill|stroke)="(#[0-9a-f]{6})"/gi)].map((m) => m[1].toLowerCase());
const untokened = (colors) => colors.filter((color) => !tokens.has(color) && !roles.has(color));
const built = build();
const stale = (files) => Object.keys(built).filter((name) => files[name] !== built[name]);

test("the Lottie favicon is a 32 px loop of shape layers under one fit layer", () => {
	const animation = JSON.parse(read("../favicon.json"));
	assert.equal(animation.w, 32);
	assert.equal(animation.h, 32);
	assert.ok(animation.op > animation.ip && animation.fr > 0);
	const fit = animation.layers.filter((layer) => layer.ty === 3);
	const shapes = animation.layers.filter((layer) => layer.ty === 4);
	assert.equal(fit.length, 1);
	assert.equal(shapes.length + fit.length, animation.layers.length);
	assert.ok(shapes.length > 0 && shapes.every((layer) => layer.parent === fit[0].ind));
});

test("the committed favicon files equal the generator's output", () => {
	assert.deepEqual(stale({ json: read("../favicon.json"), svg: read("../favicon.svg") }), []);
});

test("planted: a hand edit of a built file fails the generator check", () => {
	assert.deepEqual(stale({ json: built.json, svg: built.svg.replace("<svg", "<svg data-edit") }), ["svg"]);
});

test("every favicon colour is a house token or a mascot role", () => {
	assert.deepEqual(untokened(lottieColors(JSON.parse(read("../favicon.json")))), []);
	assert.deepEqual(untokened(svgColors(read("../favicon.svg"))), []);
});

test("planted: a colour that is neither a token nor a role fails the colour check", () => {
	assert.deepEqual(untokened(svgColors('<rect fill="#ff00ff"/>')), ["#ff00ff"]);
});

// The animated icon stopped the page's hold pushes in the off-live drag smoke, so the page keeps the static one.
test("the page links the static icon and does not start the animated one", () => {
	const page = read("../index.html");
	assert.match(page, /<link rel="icon" type="image\/svg\+xml" href="\.\/favicon\.svg" \/>/);
	assert.doesNotMatch(page, /startFavicon/);
});

run();
