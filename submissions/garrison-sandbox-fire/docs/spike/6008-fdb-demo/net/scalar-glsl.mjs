// GLSL functions written in float scalars only, run as JavaScript: the shader text is the one definition of
// a per-pixel rule, and node runs that same text. A float declaration is the only change JavaScript needs.

const clamp = (value, low, high) => Math.min(Math.max(value, low), high);
const BUILTINS = {
	abs: Math.abs, min: Math.min, max: Math.max, sqrt: Math.sqrt, cos: Math.cos, asin: Math.asin, acos: Math.acos, floor: Math.floor, clamp,
	mix: (from, to, share) => from + (to - from) * share,
	smoothstep: (start, end, value) => { const share = clamp((value - start) / (end - start), 0, 1); return share * share * (3 - 2 * share); },
};

// The named functions of the source; `imports` gives the functions it calls that are not in it.
export function scalarGlslFunctions(source, names, imports = {}) {
	const body = source.replace(/\/\/[^\n]*/g, "")
		.replace(/\bfloat\s+(\w+)\s*\(([^)]*)\)\s*\{/g, (_, name, parameters) => `function ${name}(${parameters.replace(/\bfloat\s+/g, "")}) {`)
		.replace(/\bfloat\s+(\w+)\s*=/g, "let $1 =");
	if (/\b(float|int|vec[234]|uniform)\b/.test(body)) throw new Error("the shader functions stay in float scalars");
	const parameters = { ...BUILTINS, ...imports };
	return new Function(...Object.keys(parameters), `${body}\nreturn { ${names.join(", ")} };`)(...Object.values(parameters));
}
