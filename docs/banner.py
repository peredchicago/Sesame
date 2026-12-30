"""Draws docs/banner.gif and docs/banner.png from banner.html.
uv run --no-project --with playwright python docs/banner.py   (needs Google Chrome and ffmpeg)"""
import shutil, subprocess, tempfile
from pathlib import Path
from playwright.sync_api import sync_playwright
ICI = Path(__file__).parent; T = Path(tempfile.mkdtemp()); IPS, DUREE = 25, 7.5
with sync_playwright() as p:
    b = p.chromium.launch(channel="chrome")
    g = b.new_page(viewport={"width": 1280, "height": 720}, device_scale_factor=1.25)
    g.goto((ICI / "banner.html").as_uri()); g.wait_for_function("window.pret && [...document.images].every(i => i.complete)")
    for i in range(int(IPS * DUREE)):
        g.evaluate("t => dessine(t)", i / IPS); g.screenshot(path=T / f"{i:04}.png")
    s = b.new_page(viewport={"width": 1280, "height": 720}, device_scale_factor=1.5)
    s.goto((ICI / "banner.html").as_uri()); s.wait_for_function("window.pret && [...document.images].every(i => i.complete)")
    s.evaluate("dessine(2.7)"); s.screenshot(path=ICI / "banner.png"); b.close()
subprocess.run(["ffmpeg", "-v", "error", "-y", "-framerate", str(IPS), "-i", str(T / "%04d.png"), "-filter_complex",
                "split[a][b];[a]palettegen=stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle", "-loop", "0", str(ICI / "banner.gif")], check=True)
shutil.rmtree(T); print((ICI / "banner.gif").stat().st_size // 1024, "KB")
