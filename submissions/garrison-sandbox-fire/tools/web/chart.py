#!/usr/bin/env python3
"""The web client's colour checker (toon-to-pbr-chart skill), in the browser.

Loads the chart scene (client/chart/chart.tscn, exported by export.sh) in
headless Chromium on the GPU at 600 x 400, one configuration a page load,
screenshots it, reads the 24 patch centres, and scores CIEDE2000 against the
ColorChecker reference (lit: the patch; shade: the patch times the shade colour
in linear light). Scans the sun energy for the best lit mean, then runs the
four lanes; planted lanes (textures holding linear values) must miss.
Usage: chart.py <base url>   (e.g. http://127.0.0.1:8098/index.html)
The colour maths follow interactor-garment-dress's chart.gd: sRGB (D65) to
Lab D50 through Bradford, CIEDE2000 (Sharma, Wu, Dalal 2005), kL=kC=kH=1."""
import asyncio, csv, io, json, math, os, sys
from playwright.async_api import async_playwright
from PIL import Image

SHADE = [200, 180, 210]
HERE = os.path.dirname(os.path.abspath(__file__))

def to_lin(c): return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
def lin_to_lab(c):
    r, g, b = c
    X = 0.4124564 * r + 0.3575761 * g + 0.1804375 * b
    Y = 0.2126729 * r + 0.7151522 * g + 0.072175 * b
    Z = 0.0193339 * r + 0.119192 * g + 0.9503041 * b
    x50 = 1.0478112 * X + 0.0228866 * Y - 0.050127 * Z
    y50 = 0.0295424 * X + 0.9904844 * Y - 0.0170491 * Z
    z50 = -0.0092345 * X + 0.0150436 * Y + 0.7521316 * Z
    f = lambda t: t ** (1 / 3) if t > 216 / 24389 else (24389 / 27 * t + 16) / 116
    fx, fy, fz = f(x50 / 0.96422), f(y50), f(z50 / 0.82521)
    return [116 * fy - 16, 500 * (fx - fy), 200 * (fy - fz)]
def srgb_to_lab(rgb8): return lin_to_lab([to_lin(v / 255) for v in rgb8])
def de2000(l1, l2):
    rad = math.pi / 180
    C1, C2 = math.hypot(l1[1], l1[2]), math.hypot(l2[1], l2[2])
    Cb = (C1 + C2) / 2
    G = 0.5 * (1 - math.sqrt(Cb ** 7 / (Cb ** 7 + 25 ** 7)))
    ap1, ap2 = (1 + G) * l1[1], (1 + G) * l2[1]
    Cp1, Cp2 = math.hypot(ap1, l1[2]), math.hypot(ap2, l2[2])
    hue = lambda b, a: 0.0 if (b == 0 and a == 0) else (math.degrees(math.atan2(b, a)) % 360)
    hp1, hp2 = hue(l1[2], ap1), hue(l2[2], ap2)
    dLp, dCp = l2[0] - l1[0], Cp2 - Cp1
    dhp = 0.0
    if Cp1 * Cp2 != 0:
        dhp = hp2 - hp1
        if dhp > 180: dhp -= 360
        elif dhp < -180: dhp += 360
    dHp = 2 * math.sqrt(Cp1 * Cp2) * math.sin(dhp / 2 * rad)
    Lbp, Cbp = (l1[0] + l2[0]) / 2, (Cp1 + Cp2) / 2
    hbp = hp1 + hp2
    if Cp1 * Cp2 != 0:
        if abs(hp1 - hp2) <= 180: hbp /= 2
        else: hbp = (hbp + 360) / 2 if hp1 + hp2 < 360 else (hbp - 360) / 2
    T = 1 - 0.17 * math.cos((hbp - 30) * rad) + 0.24 * math.cos(2 * hbp * rad) + 0.32 * math.cos((3 * hbp + 6) * rad) - 0.2 * math.cos((4 * hbp - 63) * rad)
    dTh = 30 * math.exp(-(((hbp - 275) / 25) ** 2))
    Rc = 2 * math.sqrt(Cbp ** 7 / (Cbp ** 7 + 25 ** 7))
    Sl = 1 + 0.015 * (Lbp - 50) ** 2 / math.sqrt(20 + (Lbp - 50) ** 2)
    Sc, Sh = 1 + 0.045 * Cbp, 1 + 0.015 * Cbp * T
    Rt = -math.sin(2 * dTh * rad) * Rc
    return math.sqrt((dLp / Sl) ** 2 + (dCp / Sc) ** 2 + (dHp / Sh) ** 2 + Rt * (dCp / Sc) * (dHp / Sh))

PATCHES = [r for r in csv.DictReader(open(os.path.join(HERE, "../../client/chart/colorchecker2005.csv")))]
# The published reference pairs of Sharma, Wu and Dalal: the scorer must match them.
for a, b, want in [([50, 2.6772, -79.7751], [50, 0, -82.7485], 2.0425), ([50, -1.3802, -84.2814], [50, 0, -82.7485], 1.0000), ([2.0776, 0.0795, -1.135], [0.9033, -0.0636, -0.5514], 0.9082)]:
    assert abs(de2000(a, b) - want) < 1e-4, (a, b, de2000(a, b))

def score(png, front):
    img = Image.open(io.BytesIO(png)).convert("RGB")
    sx, sy = img.width / 600, img.height / 400
    sl = [to_lin(v / 255) for v in SHADE]
    rows = []
    for i, p in enumerate(PATCHES):
        got = img.getpixel((int(((i % 6) + 0.5) * 100 * sx), int(((i // 6) + 0.5) * 100 * sy)))
        s = [int(p["srgb_r"]), int(p["srgb_g"]), int(p["srgb_b"])]
        want = [float(p["L_d50"]), float(p["a_d50"]), float(p["b_d50"])] if front else lin_to_lab([to_lin(s[k] / 255) * sl[k] for k in range(3)])
        rows.append((int(p["no"]), p["name"], got, de2000(want, srgb_to_lab(got))))
    des = [r[3] for r in rows]
    return sum(des) / len(des), max(rows, key=lambda r: r[3]), rows

async def main(base):
    async with async_playwright() as p:
        b = await p.chromium.launch(args=["--use-angle=gl", "--enable-gpu", "--ignore-gpu-blocklist"])
        async def shot(front, planted, energy, shadek=1.0):
            pg = await b.new_page(viewport={"width": 600, "height": 400}, device_scale_factor=1)
            ready = asyncio.Event()
            pg.on("console", lambda m: ready.set() if m.text.startswith("CHART_READY") else None)
            await pg.goto(f"{base}?front={int(front)}&planted={int(planted)}&energy={energy}&shadek={shadek}")
            await asyncio.wait_for(ready.wait(), 60)
            await pg.wait_for_timeout(300)
            png = await pg.screenshot()
            await pg.close()
            return score(png, front)
        scan = []
        e = 0.8
        while e <= 1.6001:
            m, _, _ = await shot(True, False, round(e, 2))
            scan.append((round(e, 2), round(m, 2)))
            e += 0.05
        best = min(scan, key=lambda t: t[1])[0]
        print("scan (sun energy, lit mean dE00):", scan)
        # the shade correction at that energy: MToon's shade colour scaled in linear light
        kscan = []
        k = 0.50
        while k <= 1.0001:
            m, _, _ = await shot(False, False, best, round(k, 3))
            kscan.append((round(k, 3), round(m, 2)))
            k += 0.025
        bestk = min(kscan, key=lambda t: t[1])[0]
        print("scan (shade factor k, shade mean dE00):", kscan)
        ok = True
        record = {"shade": SHADE, "energy": best, "shadek": bestk, "scan": scan, "kscan": kscan, "lanes": []}
        for front, planted, want_pass in [(True, False, True), (False, False, True), (True, True, False), (False, True, False)]:
            m, worst, rows = await shot(front, planted, best, bestk)
            passed = m <= 2.0
            ok = ok and passed == want_pass
            print(f"{'front' if front else 'back':6s} {'planted' if planted else 'srgb':7s} energy {best:.2f} k {bestk:.3f}  mean {m:5.2f}  max {worst[3]:5.2f} ({worst[0]} {worst[1]})  {'pass' if passed else 'miss'}{'' if passed == want_pass else '  <- WRONG'}")
            record["lanes"].append({"light": "front" if front else "back", "tex": "planted" if planted else "srgb", "mean": round(m, 3), "max": round(worst[3], 3), "rows": [[r[0], r[1], r[2], round(r[3], 2)] for r in rows]})
        await b.close()
        print("RESULT:", "OK" if ok else "FAIL")
        json.dump(record, open(os.path.join(HERE, "../../client/chart/chart.json"), "w"), indent=1)
        sys.exit(0 if ok else 1)

asyncio.run(main(sys.argv[1]))
