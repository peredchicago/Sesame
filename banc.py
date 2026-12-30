"""Essai de bout en bout sur un bureau caché : uv run --no-project --with websocket-client --with trustme python banc.py [chrome|brave|msedge]
Rien n'apparaît à l'écran. Seule différence avec sesame.exe : F8 est remplacé par un événement Windows."""
import ctypes as C, ctypes.wintypes as W, http.server, json, os, shutil, ssl, subprocess, sys, threading, time, urllib.request
from pathlib import Path
import trustme, websocket
ICI = Path(__file__).parent; E = ICI / "_essai"; E.mkdir(exist_ok=True)
NAV = {"chrome": r"C:\Program Files\Google\Chrome\Application\chrome.exe", "brave": r"C:\Program Files\BraveSoftware\Brave-Browser\Application\brave.exe",
       "msedge": r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"}[sys.argv[1] if len(sys.argv) > 1 else "chrome"]
SITE, COMPTE, WEB, DBG = "essai-sesame.fr", "banc", 9484, 9485
u, k, a = C.WinDLL("user32", use_last_error=True), C.WinDLL("kernel32", use_last_error=True), C.WinDLL("advapi32", use_last_error=True)
u.CreateDesktopW.restype = W.HANDLE; k.CreateEventW.restype = W.HANDLE
rates = []
def ok(v, quoi, info=""):
    print(("OK    " if v else "RATE  ") + quoi, "" if v else info, flush=True)
    if not v: rates.append(quoi)
PAGE = """<!doctype html><meta charset=utf-8><title>Inscription</title><input id=nom><input id=p1 type=password><input id=p2 type=password><input id=vu type=text>
<script>window.n=0;for(const i of document.querySelectorAll('input[type=password]'))i.addEventListener('input',()=>n++)</script>"""
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(s):
        b = (PAGE.replace('<input id=p2 type=password>', '') if s.path == '/connexion' else PAGE).encode(); s.send_response(200); s.send_header("Content-Type", "text/html"); s.send_header("Content-Length", str(len(b))); s.end_headers(); s.wfile.write(b)
    def log_message(s, *x): pass
srv = http.server.ThreadingHTTPServer(("127.0.0.1", WEB), H); cx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); trustme.CA().issue_cert(f"www.{SITE}").configure_cert(cx)
srv.socket = cx.wrap_socket(srv.socket, server_side=True); threading.Thread(target=srv.serve_forever, daemon=True).start()
bureau = u.CreateDesktopW("SesameBanc", None, None, 0, 0x10000000, None)
assert bureau, C.get_last_error()
class SI(C.Structure):
    _fields_ = [("cb", W.DWORD), ("r", W.LPWSTR), ("lpDesktop", W.LPWSTR), ("t", W.LPWSTR)] + [(x, W.DWORD) for x in "a b c d e f g flags".split()] + [("sw", W.WORD), ("r2", W.WORD), ("r3", C.c_void_p), ("i", W.HANDLE), ("o", W.HANDLE), ("er", W.HANDLE)]
class PI(C.Structure): _fields_ = [("p", W.HANDLE), ("t", W.HANDLE), ("pid", W.DWORD), ("tid", W.DWORD)]
def lance(cmd, sortie=None, env=None):
    s = SI(); s.cb = C.sizeof(s); s.lpDesktop = "WinSta0\\SesameBanc"; pi = PI(); h = None
    if sortie:
        import msvcrt
        f = open(sortie, "wb"); h = msvcrt.get_osfhandle(f.fileno()); os.set_handle_inheritable(h, True); s.flags = 0x100; s.o = s.er = h
    bloc = None
    if env: bloc = C.create_unicode_buffer("\0".join(f"{x}={y}" for x, y in {**os.environ, **env}.items()) + "\0\0")
    if not k.CreateProcessW(None, C.create_unicode_buffer(subprocess.list2cmdline(cmd)), None, None, bool(sortie), 0x400 | 0x08000000, bloc, None, C.byref(s), C.byref(pi)): raise C.WinError(C.get_last_error())
    return pi
def fini(pi, ms):
    if k.WaitForSingleObject(W.HANDLE(pi.p), ms) != 0: return None
    c = W.DWORD(); k.GetExitCodeProcess(W.HANDLE(pi.p), C.byref(c)); return c.value
def oublie(): a.CredDeleteW(f"Sesame/{SITE}/{COMPTE}", 1, 0)
maison = E / "maison"; shutil.rmtree(maison, ignore_errors=True); maison.mkdir()
profil = E / "profil"; shutil.rmtree(profil, ignore_errors=True); oublie()
nav = lance([NAV, f"--user-data-dir={profil}", f"--remote-debugging-port={DBG}", "--remote-allow-origins=*", "--no-first-run", "--no-default-browser-check", "--ignore-certificate-errors", "--mute-audio",
             "--disable-gpu", f"--host-resolver-rules=MAP *:443 127.0.0.1:{WEB}", f"https://www.{SITE}/"])
try:
    for _ in range(60):
        try: cible = next(t for t in json.load(urllib.request.urlopen(f"http://127.0.0.1:{DBG}/json", timeout=2)) if t["type"] == "page" and SITE in t["url"]); break
        except Exception: time.sleep(.5)
    ws = websocket.create_connection(cible["webSocketDebuggerUrl"], timeout=10); num = [0]
    def cdp(m, **p):
        num[0] += 1; ws.send(json.dumps({"id": num[0], "method": m, "params": p}))
        while True:
            r = json.loads(ws.recv())
            if r.get("id") == num[0]: return r.get("result", {})
    def js(e): return cdp("Runtime.evaluate", expression=e, returnByValue=True).get("result", {}).get("value")
    cdp("Emulation.setFocusEmulationEnabled", enabled=True); time.sleep(1.5)
    pid_nav = nav.pid; fen = []
    @C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def vue(h, _):
        n = C.create_unicode_buffer(100); u.GetClassNameW(h, n, 100)
        if n.value == "Chrome_WidgetWin_1" and u.IsWindowVisible(h): fen.append(h)
        return True
    u.EnumDesktopWindows(W.HANDLE(bureau), vue, 0)
    assert fen, "fenetre du navigateur introuvable"
    ev = k.CreateEventW(None, False, False, "Local\\SesameEssai")
    evo = k.CreateEventW(None, False, False, "Local\\SesameEssaiOui")
    def f8(): k.SetEvent(W.HANDLE(ev))
    def oui(): k.SetEvent(W.HANDLE(evo))
    def sesame(mode, site=SITE, j="journal.txt", *onglet): return lance([str(E / "sesame-essai.exe"), mode, site, COMPTE, *onglet], E / j, {"SESAME_FENETRE": str(fen[0]), "SESAME_LANG": "fr", "USERPROFILE": str(maison)})
    def journal(j="journal.txt"): return (E / j).read_text("utf-8", "replace")
    def attend(mot, s=12, j="journal.txt"):
        fin = time.time() + s
        while time.time() < fin:
            if mot in journal(j): return True
            time.sleep(.1)
        return False
    def curseur(i): js(f"document.getElementById('{i}').focus()"); time.sleep(.3)
    p = sesame("--connecter"); ok(fini(p, 8000) == 5, "connecter sans mot de passe garde : refuse", journal())
    curseur("nom"); p = sesame("--creer"); ok(attend("en attente"), "la fenetre attend F8", journal()); time.sleep(.5)
    f8(); time.sleep(4); ok(js("p1.value+p2.value+nom.value+vu.value") == "", "champ de texte visible : rien d'ecrit", journal())
    curseur("p1"); f8(); ok(attend("rempli (1)"), "premier champ rempli", journal())
    curseur("p2"); f8(); ok(attend("rempli (2)"), "confirmation remplie", journal())
    v = js("p1.value") or ""
    ok(len(v) == 20 and js("p1.value===p2.value"), "20 signes, identiques dans les deux champs")
    ok((js("n") or 0) >= 2, "la page est prevenue de la saisie", js("n"))
    ok(v and v not in journal(), "le mot de passe n'est pas dans le journal")
    k.TerminateProcess(W.HANDLE(p.p), 0); time.sleep(.3)
    js("p1.value='';p2.value=''"); curseur("p1"); p = sesame("--connecter", j="j2.txt"); attend("en attente", j="j2.txt"); time.sleep(.5); f8()
    ok(attend("rempli (1)", j="j2.txt") and js("p1.value") == v, "reconnexion : le meme mot de passe revient", journal("j2.txt")); k.TerminateProcess(W.HANDLE(p.p), 0)
    js("p1.value=''"); p = sesame("--creer", "tiktok.com", "j3.txt"); attend("en attente", j="j3.txt"); time.sleep(.5); f8()
    ok(attend("refus", j="j3.txt") and js("p1.value") == "", "mauvais site : rien d'ecrit", journal("j3.txt")); k.TerminateProcess(W.HANDLE(p.p), 0)
    # Un seul Oui, curseur ailleurs : tout doit se remplir.
    oublie(); shutil.rmtree(maison); maison.mkdir()
    js("p1.value='';p2.value='';n=0"); curseur("nom"); p = sesame("--creer", j="j5.txt"); attend("en attente", j="j5.txt"); oui()
    ok(fini(p, 15000) == 0, "Oui : Sesame se termine seul", journal("j5.txt"))
    v = js("p1.value") or ""
    ok(len(v) == 20 and js("p1.value===p2.value") and js("nom.value+vu.value") == "", "Oui : les deux champs remplis, rien ailleurs", journal("j5.txt"))
    ok((js("n") or 0) >= 2, "Oui : la page est prevenue")
    fic = maison / "Sesame/mots-de-passe.txt"
    ok(fic.exists() and fic.read_text("utf-8") == f"{SITE} | {COMPTE} | {v}\n", "Oui : le fichier contient le compte")
    ok(v and v not in journal("j5.txt"), "Oui : le mot de passe n'est pas dans le journal")
    cdp("Page.navigate", url=f"https://www.{SITE}/connexion"); time.sleep(2)
    p = sesame("--connecter", j="j6.txt"); attend("en attente", j="j6.txt"); oui()
    ok(fini(p, 15000) == 0 and js("p1.value") == v, "Oui : connexion avec le meme mot de passe", journal("j6.txt"))
    js("p1.value=''"); p = sesame("--creer", "tiktok.com", "j7.txt"); attend("en attente", j="j7.txt"); oui()
    ok(attend("aucun champ", 20, "j7.txt") and js("p1.value") == "", "Oui : mauvais site, rien d'ecrit", journal("j7.txt")); k.TerminateProcess(W.HANDLE(p.p), 0)
    cdp("Page.navigate", url=f"https://www.{SITE}/"); time.sleep(1.5)
    # Onglet en arriere-plan : un autre onglet est devant.
    js("p1.value='';p2.remove()"); cdp("Emulation.setFocusEmulationEnabled", enabled=False)
    cdp("Target.createTarget", url="about:blank"); time.sleep(2)
    ok(js("document.visibilityState") == "hidden", "la page est bien derriere un autre onglet", js("document.visibilityState"))
    p = sesame("--connecter", SITE, "j8.txt"); attend("en attente", j="j8.txt"); oui()
    ok(attend("aucun champ", 20, "j8.txt"), "onglet cache sans titre : rien trouve", journal("j8.txt")); k.TerminateProcess(W.HANDLE(p.p), 0)
    p = sesame("--connecter", SITE, "j9.txt", "Inscription"); attend("en attente", j="j9.txt"); oui()
    ok(fini(p, 15000) == 0 and js("p1.value") == v and js("document.visibilityState") == "visible", "onglet cache : affiche et rempli apres un seul Oui", journal("j9.txt"))
    # Le meme onglet, deja devant : il doit etre reconnu aussi.
    js("p1.value=''"); p = sesame("--connecter", SITE, "j10.txt", "Inscription"); attend("en attente", j="j10.txt"); oui()
    ok(fini(p, 15000) == 0 and js("p1.value") == v and "introuvable" not in journal("j10.txt"), "onglet deja devant : reconnu", journal("j10.txt"))
    cdp("Emulation.setFocusEmulationEnabled", enabled=True)
    # La vraie version ne doit pas reagir a une touche simulee ni a l'evenement d'essai.
    p = lance([str(ICI / "sesame.exe"), "--creer", SITE, COMPTE], E / "j4.txt", {"SESAME_LANG": "fr", "USERPROFILE": str(maison)}); attend("en attente", j="j4.txt"); time.sleep(.5); f8(); oui(); time.sleep(2)
    ok(journal("j4.txt").strip().endswith("en attente du Oui"), "vraie version : l'evenement d'essai ne fait rien", journal("j4.txt")); k.TerminateProcess(W.HANDLE(p.p), 0)
finally:
    oublie(); a.CredDeleteW(f"Sesame/tiktok.com/{COMPTE}", 1, 0)
    try: cdp("Browser.close")
    except Exception: pass
    if fini(nav, 8000) is None: k.TerminateProcess(W.HANDLE(nav.p), 0)
print("FINI", len(rates), "rate(s)"); sys.exit(bool(rates))
