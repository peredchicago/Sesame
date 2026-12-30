"""Draws natif/sesame.ico, a sesame seed. uv run --no-project --with pillow python docs/icone.py"""
import io, struct
from pathlib import Path
from PIL import Image, ImageDraw
def dessin(n):
    N = n * 8; im = Image.new("RGBA", (N, N)); d = ImageDraw.Draw(im); e = N * .72 / 20
    d.rounded_rectangle((0, 0, N - 1, N - 1), N * .22, fill="#9678ff")
    def b(p, t): return tuple(sum(c * q[i] for c, q in zip(((1-t)**3, 3*(1-t)**2*t, 3*(1-t)*t*t, t**3), p)) for i in (0, 1))
    courbes = [((6,0),(9.5,5),(12,9),(12,13)), ((12,13),(12,21.7),(0,21.7),(0,13)), ((0,13),(0,9),(2.5,5),(6,0))]
    d.polygon([(N/2 + (x-6)*e, N/2 + (y-9.8)*e) for c in courbes for x, y in (b(c, t/60) for t in range(60))], fill="#17151f")
    return im.resize((n, n), Image.LANCZOS)
tailles, images = (16, 20, 24, 32, 48, 64, 256), []
for n in tailles: f = io.BytesIO(); dessin(n).save(f, "PNG"); images.append(f.getvalue())
place, tete = 6 + 16 * len(tailles), struct.pack("<HHH", 0, 1, len(tailles))
for n, o in zip(tailles, images): tete += struct.pack("<BBBBHHII", n % 256, n % 256, 0, 0, 1, 32, len(o), place); place += len(o)
(Path(__file__).parent.parent / "natif/sesame.ico").write_bytes(tete + b"".join(images))
