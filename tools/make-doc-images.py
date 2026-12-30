#!/usr/bin/env python3
"""Builds the documentation images in docs/img and docs/screens from the host preview renders.

    make -C test/host preview        # renders test/host/build/doc_*.png (made-up data)
    python3 tools/make-doc-images.py # needs Google Chrome (headless) for SVG -> PNG

The annotated diagrams are SVG drawn here around the firmware's own screen renders; the tap areas come
from test/host/build/doc_hits.json, which the preview writes from the renderer, so they match the firmware.
"""
import json
import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
BUILD = ROOT / "test/host/build"
IMG = ROOT / "docs/img"
SCREENS = ROOT / "docs/screens"
CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"

FONT = "-apple-system, 'Helvetica Neue', Helvetica, Arial, sans-serif"
INK = "#e8eef0"
MUTED = "#9fb0b7"
BG = "#11181b"
ACCENT = "#4cc38a"


def screen(name):
    return (BUILD / f"{name}.png").resolve().as_uri()


def svg_doc(w, h, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
            f'width="{w}" height="{h}" viewBox="0 0 {w} {h}">'
            f'<rect width="{w}" height="{h}" fill="{BG}"/>'
            f'<style>text{{font-family:{FONT};}} image{{image-rendering:pixelated;}}</style>{body}</svg>')


def device(x, y, name, scale):
    """The screen render inside a simple dark bezel."""
    w, h = 480 * scale, 320 * scale
    pad = 14 * scale // 2
    return (f'<rect x="{x - pad}" y="{y - pad}" width="{w + 2 * pad}" height="{h + 2 * pad}" rx="{pad}" '
            f'fill="#050607" stroke="#2c3338" stroke-width="2"/>'
            f'<image x="{x}" y="{y}" width="{w}" height="{h}" href="{screen(name)}"/>')


def leader(x1, y1, x2, y2, color):
    """A 3 px line with a 1 px black edge on each side, so it stays visible over the screen."""
    return (f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#000" stroke-width="5" stroke-linecap="round"/>'
            f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{color}" stroke-width="3" stroke-linecap="round"/>')


def callout(px, py, lx, ly, text, anchor, num):
    """A numbered label at (lx, ly) with a leader line to the point (px, py)."""
    tx = lx + (22 if anchor == "start" else -22)
    return (leader(lx, ly, px, py, ACCENT) +
            f'<circle cx="{px}" cy="{py}" r="7" fill="{ACCENT}" stroke="#000" stroke-width="2"/>'
            f'<circle cx="{lx}" cy="{ly}" r="14" fill="{ACCENT}"/>'
            f'<text x="{lx}" y="{ly + 6}" font-size="16" font-weight="700" fill="#062014" text-anchor="middle">{num}</text>'
            f'<text x="{tx}" y="{ly + 7}" font-size="20" fill="{INK}" text-anchor="{anchor}">{text}</text>')


def screen_tour():
    """Numbered labels around all four sides of the screen, each near the part it names."""
    s, ox, oy = 2, 480, 150
    w, h = 960 + 2 * ox, 640 + 2 * oy
    P = lambda x, y: (ox + x * s, oy + y * s)  # noqa: E731
    top1, top2, bot1, bot2 = 42, 96, oy + 640 + 62, oy + 640 + 116
    L, R = ox - 36, ox + 960 + 36
    items = [
        # (point on the 480x320 screen, label position, anchor, text)
        ((60, 40), (L, 200), "end", "Latest BG and trend arrow"),
        ((212, 36), (ox + 260, top2), "start", "COB | IOB: carbs on board, insulin on board"),
        ((450, 30), (R, 210), "start", "Clock"),
        ((344, 22), (ox + 900, top1), "start", "Microphone (when turned on)"),
        ((215, 88), (ox + 40, top1), "start", "Estimated BG: where the forecast ends up"),
        ((22, 90), (L, 330), "end", "Change since last reading, age"),
        ((90, 219), (L, 470), "end", "Basal: delivered (solid), scheduled (dashed)"),
        ((110, 247), (L, 560), "end", "Readings, coloured by range"),
        ((18, 250), (L, 650), "end", "Carb and insulin scale (g/h)"),
        ((420, 70), (R, 300), "start", "Current basal rate"),
        ((336, 150), (R, 420), "start", "Now (dotted line)"),
        ((425, 232), (R, 560), "start", "BG scale; target range in green"),
        ((400, 292), (R, 720), "start", "Next 2 hours, projected"),
        ((380, 236), (R, 490), "start", "Forecast BG line"),
        ((12, 310), (ox + 40, bot1), "start", "Graph length: 6, 12 or 24 h"),
        ((316, 262), (ox + 600, bot1), "start", "Carbs absorbing (pink), insulin acting (blue)"),
        ((296, 243), (ox + 380, bot2), "start", "Carbs (g) and boluses (u)"),
    ]
    body = device(ox, oy, "tour_main", s)
    for n, ((x, y), (lx, ly), anchor, text) in enumerate(items, 1):
        px, py = P(x, y)
        body += callout(px, py, lx, ly, text, anchor, n)
    return svg_doc(w, h, body), (w, h)


def touch_zones(hits):
    s, ox, oy = 2, 40, 110
    w, h = 960 + 2 * ox, 640 + oy + 50
    body = device(ox, oy, "tour_main", s)
    zones = [  # (hit area, colour, label, label row)
        ("carbs", "#e86aa0", "Tap COB: carbs on the graph on/off", 30),
        ("clock", "#ffffff", "Tap the clock: hear the BG", 30),
        ("value", "#f6a04d", "Tap the BG: large number", 70),
        ("insulin", "#78b4e6", "Tap IOB: insulin on the graph on/off", 70),
    ]
    for key, color, label, row in zones:
        x0, y0, x1, y1 = hits[key]
        zx0, zx1 = ox + x0 * s + 2, ox + x1 * s - 2
        body += (f'<rect x="{zx0}" y="{oy + y0 * s + 2}" width="{zx1 - zx0}" height="{(y1 - y0) * s - 4}" '
                 f'fill="{color}" fill-opacity="0.20" stroke="{color}" stroke-width="3" stroke-dasharray="10 6" rx="8"/>')
        cx = (zx0 + zx1) / 2
        lx = min(max(cx, 150), w - 150)
        body += (leader(cx, row + 8, cx, oy + y0 * s + 2, color) +
                 f'<text x="{lx}" y="{row}" font-size="17" font-weight="600" fill="{color}" text-anchor="middle">{label}</text>')
    x0, y0, x1, y1 = hits["graph"]
    gy = oy + (y0 + 4) * s
    body += (f'<rect x="{ox + x0 * s + 4}" y="{gy}" width="{(x1 - x0) * s - 8}" height="{(y1 - y0 - 4) * s - 4}" rx="8" '
             f'fill="{ACCENT}" fill-opacity="0.12" stroke="{ACCENT}" stroke-width="3" stroke-dasharray="10 6"/>')
    cx, cy = ox + 480, gy + 120
    body += (f'<rect x="{cx - 250}" y="{cy - 34}" width="500" height="108" rx="16" fill="#000" fill-opacity="0.82"/>'
             f'<text x="{cx}" y="{cy}" font-size="20" font-weight="700" fill="{ACCENT}" text-anchor="middle">Graph</text>'
             f'<text x="{cx}" y="{cy + 28}" font-size="17" fill="{INK}" text-anchor="middle">Tap: 6 h → 12 h → 24 h</text>'
             f'<text x="{cx}" y="{cy + 54}" font-size="17" fill="{INK}" text-anchor="middle">Swipe right: earlier · Swipe left: later</text>')
    body += (f'<text x="{w / 2}" y="{h - 14}" font-size="16" fill="{MUTED}" text-anchor="middle">'
             f'Double tap the clock for the settings address · Hold anywhere for 6 seconds for the setup hotspot</text>')
    return svg_doc(w, h, body), (w, h)


def touch_history(hits):
    s, ox, oy = 2, 40, 40
    w, h = 960 + 2 * ox, 640 + oy + 110
    body = device(ox, oy, "doc_history", s)
    x0, y0, x1, y1 = hits["now"]
    body += (f'<rect x="{ox + x0 * s}" y="{oy + y0 * s}" width="{(x1 - x0) * s}" height="{(y1 - y0) * s}" rx="8" '
             f'fill="{ACCENT}" fill-opacity="0.2" stroke="{ACCENT}" stroke-width="3" stroke-dasharray="10 6"/>')
    nx, ny = ox + (x0 + x1) * s / 2, oy + y1 * s
    body += (leader(nx, ny, nx, ny + 34, ACCENT) +
             f'<text x="{nx + 30}" y="{ny + 52}" font-size="18" font-weight="700" fill="{ACCENT}" text-anchor="end">'
             f'NOW: tap to return to the latest data</text>'
             f'<text x="{nx + 30}" y="{ny + 76}" font-size="15" fill="{MUTED}" text-anchor="end">'
             f'It also returns by itself after a minute untouched (a setting)</text>')
    bx, by = ox + 252 * s, oy + 140 * s
    body += (leader(bx, by, ox + 60, ny + 34, INK) +
             f'<circle cx="{bx}" cy="{by}" r="7" fill="{INK}" stroke="#000" stroke-width="2"/>'
             f'<text x="{ox}" y="{ny + 52}" font-size="18" font-weight="700" fill="{INK}">Which hours you are looking at</text>'
             f'<text x="{ox}" y="{ny + 76}" font-size="15" fill="{MUTED}">Swipe right for earlier, left for later</text>')
    return svg_doc(w, h, body), (w, h)


def age_stages():
    panels = [("doc_main", "Current", "A reading from 2 minutes ago."),
              ("doc_age_12", "10 minutes: the age turns orange", "Still the latest reading, getting old."),
              ("doc_age_23", "15 minutes: stale", "Value crossed out; carbs and insulin gray; NO NEW BG."),
              ("doc_age_75", "60 minutes: value hidden", "Only “---”: an hour-old number is not shown.")]
    pw, ph, gap, top = 480, 320, 40, 60
    w, h = 2 * pw + 3 * gap, 2 * (ph + top + 30) + gap
    body = ""
    for i, (name, title, sub) in enumerate(panels):
        x = gap + (i % 2) * (pw + gap)
        y = gap // 2 + (i // 2) * (ph + top + 30 + gap // 2)
        body += (f'<text x="{x}" y="{y + 24}" font-size="20" font-weight="700" fill="{INK}">{title}</text>'
                 f'<text x="{x}" y="{y + 48}" font-size="15" fill="{MUTED}">{sub}</text>'
                 f'<image x="{x}" y="{y + top}" width="{pw}" height="{ph}" href="{screen(name)}"/>'
                 f'<rect x="{x}" y="{y + top}" width="{pw}" height="{ph}" fill="none" stroke="#2c3338" stroke-width="2"/>')
    return svg_doc(w, h, body), (w, h)


def mic_states():
    """The top of the screen, zoomed, with the microphone gray (listening) and green (heard)."""
    s, cx, cw, ch, gap, top = 3, 160, 320, 60, 40, 50
    w, h = cw * s + 2 * gap, 2 * (ch * s + top) + gap
    body = ""
    for i, (name, title, sub) in enumerate([
            ("doc_mic_listening", "Listening", "Microphone setting on: a gray microphone left of the clock."),
            ("doc_mic_heard", "Heard", "After \u201cHey Gluroo\u201d it turns green while the display answers.")]):
        y = gap // 2 + i * (ch * s + top + gap // 2)
        body += (f'<text x="{gap}" y="{y + 22}" font-size="20" font-weight="700" fill="{INK}">{title}</text>'
                 f'<text x="{gap + 120}" y="{y + 22}" font-size="16" fill="{MUTED}">{sub}</text>'
                 f'<svg x="{gap}" y="{y + top - 16}" width="{cw * s}" height="{ch * s}" viewBox="{cx} 0 {cw} {ch}">'
                 f'<image width="480" height="320" href="{screen(name)}"/></svg>'
                 f'<rect x="{gap}" y="{y + top - 16}" width="{cw * s}" height="{ch * s}" fill="none" stroke="#2c3338" stroke-width="2"/>')
    return svg_doc(w, h, body), (w, h)


def to_png(svg, size, out):
    with tempfile.TemporaryDirectory() as tmp:
        src = pathlib.Path(tmp) / "img.svg"
        src.write_text(svg)
        subprocess.run([CHROME, "--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
                        "--allow-file-access-from-files", f"--window-size={size[0]},{size[1]}", f"--screenshot={out}",
                        src.as_uri()], check=True, capture_output=True)
    print("wrote", out.relative_to(ROOT))


def main():
    if not (BUILD / "tour_main.png").exists():
        sys.exit("run `make -C test/host preview` first")
    IMG.mkdir(parents=True, exist_ok=True)
    SCREENS.mkdir(parents=True, exist_ok=True)
    hits = json.loads((BUILD / "doc_hits.json").read_text())
    for name, (svg, size) in {"screen-tour": screen_tour(), "touch-zones": touch_zones(hits),
                              "touch-history": touch_history(hits), "data-age": age_stages(), "mic-states": mic_states()}.items():
        to_png(svg, size, IMG / f"{name}.png")
    for png in sorted(BUILD.glob("doc_*.png")):
        dest = SCREENS / (png.stem.removeprefix("doc_").replace("_", "-") + ".png")
        shutil.copyfile(png, dest)
        print("wrote", dest.relative_to(ROOT))


if __name__ == "__main__":
    main()
