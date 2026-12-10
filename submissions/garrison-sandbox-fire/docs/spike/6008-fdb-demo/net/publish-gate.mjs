// Gates for publishing the page. The page source holds no server address; every publish (the Pages site
// and the itch.io build) writes it in with one shared script, net/inject-server-host.mjs, which refuses an
// empty or malformed host. The itch.io build is pushed only from a commit whose ci run passed on main, by
// flake.nix (nix run .#itch), with butler from the nixpkgs flake.lock pins.
// Run: node net/publish-gate.mjs

import assert from "node:assert/strict";
import fs from "node:fs";
import { suite } from "./check.mjs";

const { test, run } = suite("publish gate");

const read = (path) => fs.readFileSync(new URL(path, import.meta.url), "utf8");
const EMPTY_META = '<meta name="hidama-server" content="" />';
const page = `<head>\n${EMPTY_META}\n</head>`;

test("the shared script writes a valid host into the page", async () => {
	const { injectServerHost } = await import("./inject-server-host.mjs");
	assert.match(injectServerHost(page, "zone.example.org:443"), /<meta name="hidama-server" content="zone\.example\.org:443" \/>/);
});

test("planted: an empty or malformed host is refused", async () => {
	const { injectServerHost } = await import("./inject-server-host.mjs");
	for (const host of ["", "-bad.example", "zone.example.org:99999x", 'zone.example" onload="x']) {
		assert.throws(() => injectServerHost(page, host), undefined, `accepted ${JSON.stringify(host)}`);
	}
});

test("a page without the empty server meta is refused", async () => {
	const { injectServerHost } = await import("./inject-server-host.mjs");
	assert.throws(() => injectServerHost("<head></head>", "zone.example.org"));
});

test("both publishes use the shared script and no copy of it", () => {
	const pages = read("../.github/workflows/pages.yml");
	assert.match(pages, /node net\/inject-server-host\.mjs \S*index\.html/, "pages.yml must call the shared script");
	const flake = read("../flake.nix");
	assert.match(flake, /node "\$out\/net\/inject-server-host\.mjs" "\$out\/index\.html"/, "the flake's html must call the shared script");
	assert.match(flake, /html = mkHtml \(builtins\.getEnv "SERVER_HOST"\)/);
	assert.match(flake, /html = mkHtml "zone\.example\.org"/, "ci's check must build the same html");
	for (const text of [pages, flake, read("../.github/workflows/itch.yml")]) {
		assert.doesNotMatch(text, /sed -i .*hidama-server/, "no copy of the injection");
	}
});

test("the itch.io build is pushed only after ci passes on main, with a pinned butler", () => {
	const text = read("../.github/workflows/itch.yml");
	assert.match(text, /workflow_run:\s*\n\s*workflows: \[ci\]/);
	assert.match(text, /branches: \[main\]/);
	assert.match(text, /github\.event\.workflow_run\.conclusion == 'success'/);
	// butler comes from nixpkgs at the flake.lock pin, not a download.
	assert.match(read("../flake.nix"), /runtimeInputs = \[ pkgs\.butler \]/);
	assert.match(read("../flake.lock"), /"nixpkgs": \{\s*"locked": \{[^}]*"narHash": "sha256-[^"]+"[^}]*"rev": "[0-9a-f]{40}"/);
	assert.doesNotMatch(text, /broth\.itch\.zone|curl /, "no butler download outside the flake");
});

const godotProject = '[application]\n\nconfig/name="hidama"\n\n[hidama]\n\nserver_host=""\n';

test("the shared script writes a valid host into the Godot project", async () => {
	const { injectGodotServerHost } = await import("./inject-server-host.mjs");
	assert.match(injectGodotServerHost(godotProject, "zone.example.org:443"), /^\[hidama\]\n\nserver_host="zone\.example\.org:443"$/m);
});

test("planted: a bad host, or a project without the empty setting, is refused for Godot", async () => {
	const { injectGodotServerHost } = await import("./inject-server-host.mjs");
	for (const host of ["", "-bad.example", 'zone.example" x="']) {
		assert.throws(() => injectGodotServerHost(godotProject, host), undefined, `accepted ${JSON.stringify(host)}`);
	}
	assert.throws(() => injectGodotServerHost(godotProject.replace('server_host=""', 'server_host="old.example"'), "zone.example.org"));
	assert.throws(() => injectGodotServerHost(read("../godot/project.godot").replace("[hidama]", "[other]"), "zone.example.org"));
	assert.doesNotThrow(() => injectGodotServerHost(read("../godot/project.godot"), "zone.example.org"));
});

test("itch.io gets only the Windows export from the flake, built with the entities-godot engine", () => {
	const text = read("../.github/workflows/itch.yml");
	assert.match(text, /SERVER_HOST: \$\{\{ vars\.CUBE_SANDBOX_SERVER_HOST \}\}/);
	assert.match(text, /run: nix run --impure -L \.#itch\n/);
	const flake = read("../flake.nix");
	assert.doesNotMatch(flake, /hidama:html/, "the web build is dropped: nothing pushes the html channel");
	assert.match(flake, /url = "https:\/\/github\.com\/V-Sekai-fire\/entities-godot\/releases\/download\/\$\{engineRelease\}/, "the Windows editor and template come from an entities-godot release");
	assert.doesNotMatch(flake, /fdb_c\.dll"/, "the entities-godot builds link no FoundationDB, so no fdb_c.dll ships");
	assert.match(flake, /butler push \$\{windows\} ifiregames\/hidama:windows/);
	assert.match(flake, /windows = mkWindowsExport serverHost;/, "the push uses the same export");
	assert.match(flake, /node net\/inject-server-host\.mjs godot\/project\.godot/, "the flake must use the shared script");
	assert.match(flake, /windows = mkWindowsExport \(builtins\.getEnv "SERVER_HOST"\)/);
	assert.match(flake, /windows-export = mkWindowsExport "zone\.example\.org"/, "ci's check must be the same export");
	assert.match(read("../.github/workflows/ci.yml"), /nix build -L '\.#checks\.x86_64-linux\.windows-export'/, "ci must run it");
	assert.doesNotMatch(text + read("../.github/workflows/ci.yml"), /godot-windows-export\.sh/, "the export runs only in the flake");
});

test("the Godot project ships in neither page bundle", () => {
	assert.match(read("../.github/workflows/pages.yml"), /run: rm -rf godot flake.nix flake.lock nix\n/, "pages.yml must leave godot/ and the flake out");
	assert.match(read("../.gitattributes"), /^\/godot export-ignore$/m, "the itch.io html must leave godot/ out");
	// The flake's html reads the export-ignore paths from .gitattributes, so it is the tree git archive gives.
	assert.match(read("../flake.nix"), /builtins\.match "\^\/\(\[\^ \]\+\) export-ignore\$"/, "the flake's html must drop the export-ignore paths");
});

run();
