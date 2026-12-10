// Writes the server address into the page, or into the Godot project, at publish. The sources hold none,
// and a build without one must never be published, so an empty or malformed host, or a file without the
// empty setting, stops the publish. Used by every publish workflow.
// Run: SERVER_HOST=<host[:port]> node net/inject-server-host.mjs index.html|godot/project.godot

import fs from "node:fs";

const EMPTY_META = '<meta name="hidama-server" content="" />';
const HOST = /^[A-Za-z0-9]([A-Za-z0-9.-]*[A-Za-z0-9])?(:[0-9]{1,5})?$/;

const EMPTY_GODOT_SETTING = /^\[hidama\]\n\nserver_host=""$/m;

function checkHost(p_host) {
	if (!HOST.test(p_host ?? "")) throw new Error(`not a server host: ${JSON.stringify(p_host)}`);
}

export function injectServerHost(p_page, p_host) {
	checkHost(p_host);
	if (!p_page.includes(EMPTY_META)) throw new Error("the page has no empty hidama-server meta");
	return p_page.replace(EMPTY_META, `<meta name="hidama-server" content="${p_host}" />`);
}

// The Godot project's hidama/server_host setting, which a desktop build connects to.
export function injectGodotServerHost(p_project, p_host) {
	checkHost(p_host);
	if (!EMPTY_GODOT_SETTING.test(p_project)) throw new Error("the project has no empty hidama/server_host setting");
	return p_project.replace(EMPTY_GODOT_SETTING, `[hidama]\n\nserver_host="${p_host}"`);
}

if (import.meta.url === `file://${process.argv[1]}`) {
	const path = process.argv[2];
	try {
		const inject = path.endsWith("project.godot") ? injectGodotServerHost : injectServerHost;
		fs.writeFileSync(path, inject(fs.readFileSync(path, "utf8"), process.env.SERVER_HOST));
	} catch (error) {
		console.error(`::error::${error.message}. Set the variable CUBE_SANDBOX_SERVER_HOST to the server host name.`);
		process.exit(1);
	}
}
