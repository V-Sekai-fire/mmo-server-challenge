// The harness the client suites share: every test runs, so one red test never hides another, and the
// process exits non-zero when any test failed.
import { Worker } from "node:worker_threads";

// A test that never returns fails by name instead of hanging its suite until a CI job timeout. No timer on
// this thread can end a test stuck in a synchronous loop, so a watchdog thread holds the time limit.
const TIME_LIMIT_MS = Number(process.env.CHECK_TIME_LIMIT_MS) || 60_000;
const WATCHDOG = `
const { parentPort, workerData: { title, limit } } = require("node:worker_threads");
const { writeSync } = require("node:fs");
const failures = [];
let timer;
parentPort.on("message", ({ started, failed }) => {
	clearTimeout(timer);
	if (failed) failures.push(failed);
	if (!started) return;
	timer = setTimeout(() => {
		failures.push(started);
		writeSync(1, "  FAIL: " + started + "\\n        no result within " + limit + " ms\\n\\n" + title + ": " + failures.length + " FAILED:\\n  - " + failures.join("\\n  - ") + "\\n");
		process.kill(process.pid, "SIGKILL");
	}, limit);
});
`;

export function suite(title) {
	const tests = [];
	return {
		test(name, body) { tests.push({ name, body }); },
		async run() {
			const watchdog = new Worker(WATCHDOG, { eval: true, workerData: { title, limit: TIME_LIMIT_MS } });
			const failures = [];
			for (const { name, body } of tests) {
				watchdog.postMessage({ started: name });
				try {
					await body();
					console.log("  ok:", name);
				} catch (error) {
					failures.push(name);
					watchdog.postMessage({ failed: name });
					console.log("  FAIL:", name, "\n       ", String(error?.message ?? error).split("\n")[0]);
				}
			}
			await watchdog.terminate();
			if (failures.length) {
				console.log(`\n${title}: ${failures.length} FAILED:\n  - ${failures.join("\n  - ")}`);
				process.exit(1);
			}
			console.log(`\n${title}: ALL ${tests.length} TESTS PASSED`);
		},
	};
}
