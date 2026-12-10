// Gates for the harness the suites share (net/check.mjs): a test that never returns fails by name and
// ends its suite non-zero, whether it waits on a promise that never settles or spins in a synchronous loop.
// Each case runs a stand-in suite in a child process, so a harness that hangs fails here by name.
// Run: node net/check-gate.mjs
import assert from "node:assert/strict";
import { spawnSync } from "node:child_process";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { suite } from "./check.mjs";

const { test, run } = suite("check gate");

const TIME_LIMIT_MS = 2000;
// Well past the time limit, so only a harness that never ends its suite reaches it.
const OUTER_LIMIT_MS = 20000;

function runStandInSuite(stuckBody) {
	const directory = mkdtempSync(join(tmpdir(), "check-gate-"));
	const file = join(directory, "stand-in-suite.mjs");
	writeFileSync(file, [
		`import { suite } from ${JSON.stringify(new URL("./check.mjs", import.meta.url).href)};`,
		`const { test, run } = suite("stand-in suite");`,
		`test("the test before", () => {});`,
		`test("the stuck test", ${stuckBody});`,
		`test("the test after", () => {});`,
		`await run();`,
	].join("\n"));
	const started = Date.now();
	const result = spawnSync(process.execPath, [file], {
		encoding: "utf8",
		timeout: OUTER_LIMIT_MS,
		env: { ...process.env, CHECK_TIME_LIMIT_MS: String(TIME_LIMIT_MS) },
	});
	rmSync(directory, { recursive: true, force: true });
	return { ...result, elapsedMs: Date.now() - started };
}

function assertFailsByName(result) {
	assert.ok(result.error?.code !== "ETIMEDOUT", `the suite ended by itself, not after ${OUTER_LIMIT_MS} ms`);
	assert.ok(result.status !== 0, `the suite exits non-zero (status ${result.status}, signal ${result.signal})`);
	assert.match(result.stdout, /^ {2}ok: the test before$/m, "the test before it ran");
	assert.match(result.stdout, /^ {2}FAIL: the stuck test$/m, "the stuck test fails by name");
	assert.match(result.stdout, /stand-in suite: 1 FAILED:\n {2}- the stuck test/, "the summary names the stuck test");
}

test("a test stuck in a synchronous loop fails by name, and its suite exits non-zero", () => {
	assertFailsByName(runStandInSuite("() => { for (;;) {} }"));
});

test("a test waiting on a promise that never settles fails by name, and its suite exits non-zero", () => {
	assertFailsByName(runStandInSuite("() => new Promise(() => {})"));
});

test("a suite whose tests all return passes at once: the time limit neither fails nor holds it", () => {
	const result = runStandInSuite("() => {}");
	assert.equal(result.status, 0, `the suite passes (stdout: ${result.stdout})`);
	assert.match(result.stdout, /stand-in suite: ALL 3 TESTS PASSED/);
	assert.ok(result.elapsedMs < TIME_LIMIT_MS, `the suite ends in ${result.elapsedMs} ms, inside the time limit`);
});

await run();
