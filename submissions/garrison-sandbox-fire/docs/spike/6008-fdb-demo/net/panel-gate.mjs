// Gates for the page's control panel: it starts hidden, and one touch-sized control shows and hides it.
// Enter VR is not in the panel: it sits on the default screen, so a headset user needs no extra tap.
// Run: node net/panel-gate.mjs

import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { suite } from "./check.mjs";

const { test, run } = suite("panel gate");
const pageSource = () => readFileSync(new URL("../index.html", import.meta.url), "utf8");

// The panel is a <details class="hud"> whose <summary> is the toggle: the browser handles tap, click and keys.
function panelOf(page) {
	const match = page.match(/<details\b([^>]*)\bclass="hud"([^>]*)>\s*<summary\b([^>]*)>([\s\S]*?)<\/summary>([\s\S]*?)<\/details>/);
	return match && { attributes: match[1] + match[2], summary: match[3], body: match[5] };
}
const ruleOf = (page, selector) => page.match(new RegExp(`${selector.replace(/[.*+?^${}()|[\]\\]/g, "\\$&")}\\s*\\{([^}]*)\\}`))?.[1];
// 44 CSS px is the WCAG 2.5.5 target size for touch.
const touchSized = (rule) => /min-height:\s*(4[4-9]|[5-9]\d)px/.test(rule ?? "") && /min-width:\s*(4[4-9]|[5-9]\d)px/.test(rule ?? "");

test("the panel starts hidden: a details element without open", () => {
	const panel = panelOf(pageSource());
	assert.ok(panel, "the panel is not a <details class=\"hud\"> with a <summary>");
	assert.doesNotMatch(panel.attributes, /\bopen\b/, "the panel starts open");
	const planted = panelOf(pageSource().replace(/<details\b([^>]*)\bclass="hud"/, '<details open$1class="hud"'));
	assert.match(planted.attributes, /\bopen\b/, "planted control: an open panel went unseen");
});

test("the toggle is touch-sized and named, and the controls stay inside the panel", () => {
	const page = pageSource(), panel = panelOf(page);
	assert.ok(panel, "no panel");
	assert.ok(touchSized(ruleOf(page, ".hud > summary")), "the summary is not at least 44 by 44 CSS px");
	assert.ok(!touchSized("min-height: 30px; min-width: 30px;"), "planted control: a 30 px toggle passed");
	assert.match(panel.summary, /aria-label="[^"]+"/, "the toggle has no accessible name");
	for (const id of ["recenter", "reset", "xrmsg"]) assert.match(panel.body, new RegExp(`id="${id}"`), `#${id} left the panel`);
});

const enterVrInPanel = (page) => /id="enterxr"/.test(panelOf(page)?.body ?? "");

test("Enter VR is on the default screen: outside the panel, a touch-sized button", () => {
	const page = pageSource();
	assert.ok(!enterVrInPanel(page), "Enter VR is inside the closed panel");
	assert.match(page, /<button class="btn xr-entry" id="enterxr"/, "Enter VR is not an .xr-entry button");
	assert.ok(touchSized(ruleOf(page, ".xr-entry")), "Enter VR is not at least 44 by 44 CSS px");
	const planted = pageSource().replace(/(<div class="row">)/, '$1<button class="btn" id="enterxr">Enter VR</button>');
	assert.ok(enterVrInPanel(planted), "planted control: Enter VR inside the panel went unseen");
});

await run();
