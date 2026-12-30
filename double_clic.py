"""Double-clic sur l'exe, sur un bureau cache : la question s'affiche, Oui copie la consigne, Non ne touche a rien.
Le presse-papiers est remis ensuite. python double_clic.py <exe> <image.png>"""
import ctypes as C, ctypes.wintypes as W, os, subprocess, sys, time
from PIL import Image
exe, img = os.path.abspath(sys.argv[1]), sys.argv[2]
u, k, g = C.WinDLL("user32"), C.WinDLL("kernel32"), C.WinDLL("gdi32")
for f in (u.CreateDesktopW, u.GetDC, g.CreateCompatibleDC, g.CreateCompatibleBitmap, u.FindWindowW, u.GetClipboardData, k.GlobalLock, k.GlobalAlloc): f.restype = C.c_void_p
k.GlobalLock.argtypes = k.GlobalUnlock.argtypes = [C.c_void_p]; u.SetClipboardData.argtypes = [W.UINT, C.c_void_p]; k.GlobalAlloc.argtypes = [W.UINT, C.c_size_t]
u.SetProcessDpiAwarenessContext(C.c_void_p(-4))
def ouvre():
    for _ in range(40):
        if u.OpenClipboard(None): return
        time.sleep(.05)
    raise SystemExit("presse-papiers occupe")
def lire():
    ouvre(); n = u.CountClipboardFormats(); h = u.GetClipboardData(13); t = None
    if h: t = C.wstring_at(k.GlobalLock(h)); k.GlobalUnlock(h)
    u.CloseClipboard(); return n, t
def ecrire(t):
    ouvre(); u.EmptyClipboard()
    if t is not None:
        b = (t + "\0").encode("utf-16le"); h = k.GlobalAlloc(2, len(b)); C.memmove(k.GlobalLock(h), b, len(b)); k.GlobalUnlock(h); u.SetClipboardData(13, h)
    u.CloseClipboard()
class SI(C.Structure):
    _fields_ = [("cb", W.DWORD), ("r", W.LPWSTR), ("d", W.LPWSTR), ("t", W.LPWSTR)] + [(x, W.DWORD) for x in "ABCDEFGH"] + [("sw", W.WORD), ("r2", W.WORD), ("r3", C.c_void_p), ("i", W.HANDLE), ("o", W.HANDLE), ("er", W.HANDLE)]
class PI(C.Structure): _fields_ = [("p", W.HANDLE), ("t", W.HANDLE), ("pid", W.DWORD), ("tid", W.DWORD)]
n, avant = lire()
if n and avant is None: raise SystemExit("le presse-papiers contient une image ou des fichiers : essai remis")
b = u.CreateDesktopW("SesameDouble", None, None, 0, 0x10000000, None); u.SetThreadDesktop(W.HANDLE(b))
bon = True
try:
    for langue, bouton in (("en", 7), ("en", 6), ("fr", 6)):
        ecrire("temoin"); os.environ["SESAME_LANG"] = langue
        s = SI(); s.cb = C.sizeof(s); s.d = "WinSta0\\SesameDouble"; p = PI()
        assert k.CreateProcessW(exe, None, None, None, False, 0x10, None, None, C.byref(s), C.byref(p))
        h = None
        for _ in range(60):
            h = u.FindWindowW("#32770", "Sesame")
            if h: break
            time.sleep(.1)
        assert h, "pas de question"
        time.sleep(.6)
        if bouton == 7:
            r = W.RECT(); u.GetWindowRect(W.HWND(h), C.byref(r)); w, l = r.right - r.left, r.bottom - r.top
            dc = u.GetDC(None); m = g.CreateCompatibleDC(W.HANDLE(dc)); bm = g.CreateCompatibleBitmap(W.HANDLE(dc), w, l); g.SelectObject(W.HANDLE(m), W.HANDLE(bm)); u.PrintWindow(W.HWND(h), W.HANDLE(m), 2)
            t = (C.c_ubyte * (w * l * 4))(); hd = (C.c_ubyte * 40)(); C.memmove(hd, (C.c_int32 * 3)(40, w, -l), 12); C.memmove(C.addressof(hd) + 12, (C.c_uint16 * 2)(1, 32), 4)
            g.GetDIBits(W.HANDLE(m), W.HANDLE(bm), 0, l, t, hd, 0); Image.frombuffer("RGB", (w, l), bytes(t), "raw", "BGRX", 0, 1).save(img)
        u.PostMessageW(W.HWND(h), 0x111, bouton, 0)
        fini = k.WaitForSingleObject(W.HANDLE(p.p), 5000) == 0; c = W.DWORD(); k.GetExitCodeProcess(W.HANDLE(p.p), C.byref(c))
        t = lire()[1]; ok = fini and c.value == 0 and (t == "temoin" if bouton == 7 else exe.lower() in t.lower() and "%s" not in t)
        bon &= ok; print("OK " if ok else "RATE", langue, "Oui" if bouton == 6 else "Non", "code", c.value)
        if bouton == 6: print(t, "\n")
finally: ecrire(avant)
r = subprocess.run([exe], capture_output=True, timeout=8, creationflags=0x08000000); ok = r.returncode == 2; bon &= ok
print("OK " if ok else "RATE", "sans argument, lance par un agent : code", r.returncode, "sans question"); sys.exit(not bon)
