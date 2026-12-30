"""La petite fenetre, sur un bureau cache.
python vue.py                       les clics fabriques ne comptent pas, la croix ferme (sesame.exe)
python vue.py image <sortie.png>    son image en double taille, en anglais (_essai/sesame-essai.exe)"""
import ctypes as C, ctypes.wintypes as W, os, sys, time
from pathlib import Path
from PIL import Image
ICI = Path(__file__).parent; u, k, g = C.WinDLL("user32"), C.WinDLL("kernel32"), C.WinDLL("gdi32")
for f in (u.CreateDesktopW, u.GetDC, g.CreateCompatibleDC, g.CreateCompatibleBitmap): f.restype = W.HANDLE
u.SetProcessDpiAwarenessContext(C.c_void_p(-4))
b = u.CreateDesktopW("SesameVue", None, None, 0, 0x10000000, None); u.SetThreadDesktop(W.HANDLE(b))
class SI(C.Structure):
    _fields_ = [("cb", W.DWORD), ("r", W.LPWSTR), ("d", W.LPWSTR), ("t", W.LPWSTR)] + [(x, W.DWORD) for x in "ABCDEFGH"] + [("sw", W.WORD), ("r2", W.WORD), ("r3", C.c_void_p), ("i", W.HANDLE), ("o", W.HANDLE), ("er", W.HANDLE)]
class PI(C.Structure): _fields_ = [("p", W.HANDLE), ("t", W.HANDLE), ("pid", W.DWORD), ("tid", W.DWORD)]
image = Path(sys.argv[2]) if sys.argv[1:2] == ["image"] else None
if image: os.environ.update(SESAME_DPI="192", SESAME_LANG="en")
exe = ICI / ("_essai/sesame-essai.exe" if image else "sesame.exe")
s = SI(); s.cb = C.sizeof(s); s.d = "WinSta0\\SesameVue"; p = PI()
assert k.CreateProcessW(None, C.create_unicode_buffer(f'"{exe}" --create example.com you@example.com'), None, None, False, 0x08000000, None, None, C.byref(s), C.byref(p))
time.sleep(2); h = u.FindWindowW("Sesame", None); r = W.RECT(); u.GetWindowRect(W.HWND(h), C.byref(r)); w, l = r.right - r.left, r.bottom - r.top
if image:
    dc = u.GetDC(None); m = g.CreateCompatibleDC(W.HANDLE(dc)); bm = g.CreateCompatibleBitmap(W.HANDLE(dc), w, l); g.SelectObject(W.HANDLE(m), W.HANDLE(bm))
    u.PrintWindow(W.HWND(h), W.HANDLE(m), 0)
    t = (C.c_ubyte * (w * l * 4))(); hd = (C.c_ubyte * 40)(); C.memmove(hd, (C.c_int32 * 3)(40, w, -l), 12); C.memmove(C.addressof(hd) + 12, (C.c_uint16 * 2)(1, 32), 4)
    g.GetDIBits(W.HANDLE(m), W.HANDLE(bm), 0, l, t, hd, 0)
    Image.frombuffer("RGB", (w, l), bytes(t), "raw", "BGRX", 0, 1).save(image); print(image, w, l)
    k.TerminateProcess(W.HANDLE(p.p), 0); sys.exit()
def clic(x, y):
    for m in (0x201, 0x202): u.PostMessageW(W.HWND(h), m, 0, y << 16 | x)
for x, y in ((0, 0), (w // 2, l // 2), (30, l - 10), (w - 10, l - 10), (w // 2, l - 30)): clic(x, y)  # le dernier : en plein sur Oui
a = k.WaitForSingleObject(W.HANDLE(p.p), 1500) == 258 and bool(u.IsWindowVisible(W.HWND(h)))
print("clics fabriques sur Oui et ailleurs, toujours en attente :", a)
clic(w - 20, 18); c = W.DWORD(); f = k.WaitForSingleObject(W.HANDLE(p.p), 4000) == 0; k.GetExitCodeProcess(W.HANDLE(p.p), C.byref(c))
print("croix, ferme avec le code 4 :", f and c.value == 4); sys.exit(not (a and f and c.value == 4))
