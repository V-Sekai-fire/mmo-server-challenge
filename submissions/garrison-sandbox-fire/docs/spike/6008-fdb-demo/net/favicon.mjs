// Draws the Lottie favicon (favicon.json) into the tab icon: each frame is rendered to a 64 px canvas
// and set as the icon at 8 frames a second. It runs only while the tab is visible and never under
// reduced motion; otherwise, and if anything fails to load, the static favicon.svg stays.

const LOTTIE_URL = "https://cdn.jsdelivr.net/npm/lottie-web@5.12.2/build/player/lottie_canvas.min.js";
const FRAMES_PER_SECOND = 8;
// Twice the 32 px icon, so a 2x tab strip scales it down smoothly instead of up.
const SIZE = 64;

function loadScript(p_document, p_url) {
	return new Promise((resolve, reject) => {
		const script = p_document.createElement("script");
		script.src = p_url;
		script.onload = resolve;
		script.onerror = reject;
		p_document.head.append(script);
	});
}

export async function startFavicon({ document = globalThis.document, window = globalThis.window } = {}) {
	if (window.matchMedia?.("(prefers-reduced-motion: reduce)").matches) return null;
	const link = document.querySelector('link[rel="icon"]');
	if (link === null) return null;
	try {
		const response = await fetch(new URL("../favicon.json", import.meta.url));
		const animationData = await response.json();
		await loadScript(document, LOTTIE_URL);
		const canvas = document.createElement("canvas");
		canvas.width = SIZE;
		canvas.height = SIZE;
		const animation = window.lottie.loadAnimation({
			renderer: "canvas",
			loop: true,
			autoplay: false,
			animationData,
			rendererSettings: { context: canvas.getContext("2d"), clearCanvas: true },
		});
		const frameCount = animationData.op - animationData.ip;
		const framesPerStep = animationData.fr / FRAMES_PER_SECOND;
		let frame = 0;
		let timer = null;
		const step = () => {
			animation.goToAndStop(frame, true);
			link.href = canvas.toDataURL("image/png");
			frame = (frame + framesPerStep) % frameCount;
		};
		const follow = () => {
			if (document.visibilityState === "visible") {
				timer ??= window.setInterval(step, 1000 / FRAMES_PER_SECOND);
			} else if (timer !== null) {
				window.clearInterval(timer);
				timer = null;
			}
		};
		document.addEventListener("visibilitychange", follow);
		follow();
		return animation;
	} catch {
		return null;
	}
}
