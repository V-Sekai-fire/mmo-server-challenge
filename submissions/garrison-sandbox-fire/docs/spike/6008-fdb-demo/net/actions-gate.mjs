// Gates for the GitHub Actions the workflows use: each must be a major that runs on Node 24, because the
// runners retire Node 20 (https://github.blog/changelog/2025-09-19-deprecation-of-node-20-on-github-actions-runners/).
// Run: node net/actions-gate.mjs

import assert from "node:assert/strict";
import fs from "node:fs";
import { suite } from "./check.mjs";

const { test, run } = suite("actions gate");

// The lowest major of each action whose runtime is Node 24.
const NODE_24_MAJOR = { checkout: 7, "setup-node": 7, "configure-pages": 6, "upload-pages-artifact": 5, "deploy-pages": 5 };

const workflowDirectory = new URL("../.github/workflows/", import.meta.url);
const workflows = () =>
	fs.readdirSync(workflowDirectory).filter((name) => name.endsWith(".yml")).map((name) => [name, fs.readFileSync(new URL(name, workflowDirectory), "utf8")]);

function outdated(p_name, p_text) {
	return [...p_text.matchAll(/uses:\s*actions\/([a-z-]+)@v(\d+)/g)]
		.filter(([, action, major]) => !(action in NODE_24_MAJOR) || Number(major) < NODE_24_MAJOR[action])
		.map(([use]) => `${p_name}: ${use}`);
}

test("every action the workflows use runs on Node 24", () => {
	assert.deepEqual(workflows().flatMap(([name, text]) => outdated(name, text)), []);
});

// deploy-pages v5 can miss an artifact uploaded earlier in the same job (actions/deploy-pages#451), so the
// Pages workflow uploads in one job and deploys in a second job that needs it.
function deployJobNeedsUpload(p_text) {
	const jobs = p_text.split(/\n  (?=[a-z-]+:\n)/).slice(1);
	const upload = jobs.find((job) => /actions\/upload-pages-artifact@/.test(job));
	const deploy = jobs.find((job) => /actions\/deploy-pages@/.test(job));
	if (!upload || !deploy || upload === deploy) return false;
	return new RegExp(`needs:\\s*\\[?\\s*${upload.match(/^([a-z-]+):/)[1]}\\b`).test(deploy);
}

test("the Pages deploy runs in its own job, after the upload job", () => {
	assert.ok(deployJobNeedsUpload(fs.readFileSync(new URL("pages.yml", workflowDirectory), "utf8")));
});

test("planted: upload and deploy in one job are caught", () => {
	const oneJob = "jobs:\n  deploy:\n    steps:\n      - uses: actions/upload-pages-artifact@v5\n      - uses: actions/deploy-pages@v5\n";
	const twoJobs = "jobs:\n  build:\n    steps:\n      - uses: actions/upload-pages-artifact@v5\n  deploy:\n    needs: build\n    steps:\n      - uses: actions/deploy-pages@v5\n";
	assert.equal(deployJobNeedsUpload(oneJob), false);
	assert.equal(deployJobNeedsUpload(twoJobs), true);
});

test("planted: a Node 20 action and an unlisted action are caught", () => {
	assert.deepEqual(outdated("planted.yml", "      - uses: actions/checkout@v4\n      - uses: actions/cache@v9\n"), [
		"planted.yml: uses: actions/checkout@v4",
		"planted.yml: uses: actions/cache@v9",
	]);
});

run();
