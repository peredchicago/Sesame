// Ce que Blood n'a pas : la touche F8, le champ sous le curseur, le coffre de Windows, la petite fenêtre.
#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <uiautomation.h>
#include <wincred.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static const GUID C_UIA = {0xff48dba4, 0x60ef, 0x4201, {0xaa, 0x87, 0x54, 0x10, 0x3e, 0xef, 0x59, 0x4e}};
static const GUID I_UIA = {0x30cbe57d, 0xd9d0, 0x452a, {0xab, 0x13, 0x7a, 0xc5, 0xac, 0x48, 0x25, 0xee}};
static const GUID I_SEL = {0xa8efa66a, 0x0fda, 0x421a, {0x91, 0x94, 0x38, 0x02, 0x1f, 0x35, 0x78, 0xea}};
static const GUID I_INV = {0xfb377fbe, 0x8ea6, 0x46d5, {0x9c, 0x73, 0x64, 0x99, 0x64, 0x2d, 0x30, 0x59}};
static const GUID I_VAL = {0xa94cd8b1, 0x0844, 0x4cd6, {0x9d, 0x2d, 0x64, 0x05, 0x37, 0xab, 0x39, 0xe9}};

static HANDLE f8;
static HWND fen;
static int fermee, oui, enfonce;
static wchar_t bouton[64];
#ifdef SESAME_ESSAI
static HANDLE oui_essai;
#endif
static wchar_t titre[128], corps[400];
static COLORREF trait_ = RGB(150, 120, 255);
static IUIAutomation *uia;
static IUIAutomationElement *champ;

// ---- F8. Seule une vraie frappe compte : une touche simulée par un programme passe sans effet.
static LRESULT CALLBACK touche(int code, WPARAM w, LPARAM l) {
    const KBDLLHOOKSTRUCT *k = (const KBDLLHOOKSTRUCT *)l;
    if (code == HC_ACTION && k->vkCode == VK_F8 && !(k->flags & (LLKHF_INJECTED | LLKHF_LOWER_IL_INJECTED))) {
        if (w == WM_KEYUP || w == WM_SYSKEYUP) SetEvent(f8);
        return 1;
    }
    return CallNextHookEx(NULL, code, w, l);
}
static DWORD WINAPI ecoute(void *x) {
    HANDLE pret = x;
    HHOOK h = SetWindowsHookExW(WH_KEYBOARD_LL, touche, GetModuleHandleW(NULL), 0);
    SetEvent(pret);
    if (!h) return 1;
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) DispatchMessageW(&m);
    return 0;
}

// ---- La petite fenêtre, en bas à droite. Elle ne prend jamais le curseur. Seule la croix arrête tout.
static int px(int v) {
#ifdef SESAME_ESSAI
    const wchar_t *d = _wgetenv(L"SESAME_DPI"); // image du README en grand
    if (d) return MulDiv(v, _wtoi(d), 96);
#endif
    return MulDiv(v, (int)GetDpiForSystem(), 96);
}
static int survol;
static RECT zone_oui(HWND h) { RECT r; GetClientRect(h, &r); return (RECT){px(20), r.bottom - px(48), r.right - px(20), r.bottom - px(14)}; }
static int sur_oui(HWND h, LPARAM l) { RECT c = zone_oui(h); return bouton[0] && PtInRect(&c, (POINT){(short)LOWORD(l), (short)HIWORD(l)}); }
// Un vrai clic de la personne : un clic fabriqué par un programme ne compte pas.
static int vrai_clic(void) {
    INPUT_MESSAGE_SOURCE s = {0};
    return GetCurrentInputMessageSource(&s) && s.originId == IMO_HARDWARE;
}
static RECT croix(HWND h) { RECT r; GetClientRect(h, &r); return (RECT){r.right - px(40), 0, r.right, px(36)}; }
static int sur_croix(HWND h, LPARAM l) { RECT c = croix(h); return PtInRect(&c, (POINT){(short)LOWORD(l), (short)HIWORD(l)}); }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_MOUSEMOVE || m == WM_MOUSELEAVE) {
        int s = m == WM_MOUSEMOVE && sur_croix(h, l);
        if (s != survol) { survol = s; RECT c = croix(h); InvalidateRect(h, &c, FALSE); }
        if (m == WM_MOUSEMOVE) { TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); }
        return 0;
    }
    if (m == WM_LBUTTONDOWN) { enfonce = sur_oui(h, l) && vrai_clic(); return 0; }
    if (m == WM_LBUTTONUP && !sur_croix(h, l)) {
        if (enfonce && sur_oui(h, l) && vrai_clic()) oui = 1;
        enfonce = 0;
        return 0;
    }
    if (m == WM_LBUTTONUP || m == WM_CLOSE) { fermee = 1; ShowWindow(h, SW_HIDE); return 0; }
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (m == WM_SETCURSOR) { 
        POINT p; GetCursorPos(&p); ScreenToClient(h, &p);
        SetCursor(LoadCursorW(NULL, survol || sur_oui(h, MAKELPARAM(p.x, p.y)) ? IDC_HAND : IDC_ARROW)); return TRUE;
    }
    if (m == WM_PAINT) {
        PAINTSTRUCT p; HDC d = BeginPaint(h, &p); RECT r; GetClientRect(h, &r);
        HBRUSH fond = CreateSolidBrush(RGB(22, 20, 30)), b = CreateSolidBrush(trait_);
        FillRect(d, &r, fond);
        RECT t = {0, 0, px(4), r.bottom}; FillRect(d, &t, b);
        HFONT g = CreateFontW(-px(16), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        HFONT c = CreateFontW(-px(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        SetBkMode(d, TRANSPARENT);
        HGDIOBJ avant = SelectObject(d, g);
        SetTextColor(d, RGB(245, 243, 250));
        RECT a = {px(20), px(14), r.right - px(48), px(38)};
        DrawTextW(d, titre, -1, &a, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        SelectObject(d, c);
        SetTextColor(d, RGB(200, 196, 212));
        RECT e = {px(20), px(42), r.right - px(16), r.bottom - px(bouton[0] ? 54 : 8)};
        DrawTextW(d, corps, -1, &e, DT_WORDBREAK | DT_NOPREFIX);
        if (bouton[0]) {
            RECT o = zone_oui(h);
            HBRUSH v = CreateSolidBrush(RGB(150, 120, 255));
            HGDIOBJ vb = SelectObject(d, v), vp = SelectObject(d, GetStockObject(NULL_PEN));
            RoundRect(d, o.left, o.top, o.right + 1, o.bottom + 1, px(10), px(10));
            SelectObject(d, vb); SelectObject(d, vp); DeleteObject(v);
            SelectObject(d, g); SetTextColor(d, RGB(22, 20, 30));
            DrawTextW(d, bouton, -1, &o, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
        }
        RECT x = croix(h);
        if (survol) { HBRUSH s = CreateSolidBrush(RGB(196, 43, 60)); FillRect(d, &x, s); DeleteObject(s); }
        HPEN trait = CreatePen(PS_SOLID, px(2) > 1 ? px(1) + 1 : 1, survol ? RGB(255, 255, 255) : RGB(200, 196, 212));
        HGDIOBJ plume = SelectObject(d, trait);
        int mx = (x.left + x.right) / 2, my = (x.top + x.bottom) / 2, k = px(5);
        MoveToEx(d, mx - k, my - k, NULL); LineTo(d, mx + k + 1, my + k + 1);
        MoveToEx(d, mx + k, my - k, NULL); LineTo(d, mx - k - 1, my + k + 1);
        SelectObject(d, plume); DeleteObject(trait);
        SelectObject(d, avant); DeleteObject(g); DeleteObject(c); DeleteObject(fond); DeleteObject(b);
        EndPaint(h, &p);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// 1 = français. SESAME_LANG=fr ou en passe devant la langue de Windows.
int32_t se_francais(void) {
    const wchar_t *v = _wgetenv(L"SESAME_LANG");
    if (v && v[0]) return _wcsnicmp(v, L"fr", 2) == 0;
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
}

// Lancé par un double-clic : une console à lui seul, et personne qui lit sa sortie. Un agent, lui, la lit.
int32_t se_double_clic(void) {
    DWORD p[2], m;
    return GetConsoleProcessList(p, 2) == 1 && GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &m) && GetConsoleMode(GetStdHandle(STD_ERROR_HANDLE), &m);
}
// Pose la question ; sur Oui, copie la consigne, où %s devient le chemin de ce programme.
void se_expliquer(const uint16_t *question, const uint16_t *consigne) {
    ShowWindow(GetConsoleWindow(), SW_HIDE);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (MessageBoxW(NULL, (const wchar_t *)question, L"Sesame", MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND) != IDYES) return;
    wchar_t ici[1024];
    DWORD n = GetModuleFileNameW(NULL, ici, 1024);
    if (!n || n >= 1024) return;
    const wchar_t *c = (const wchar_t *)consigne, *t = wcsstr(c, L"%s");
    if (!t) return;
    size_t avant = (size_t)(t - c), reste = wcslen(t + 2) + 1;
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (avant + n + reste) * sizeof(wchar_t));
    wchar_t *d = g ? GlobalLock(g) : NULL;
    if (!d) return;
    memcpy(d, c, avant * sizeof *d); memcpy(d + avant, ici, n * sizeof *d); memcpy(d + avant + n, t + 2, reste * sizeof *d);
    GlobalUnlock(g);
    if (!OpenClipboard(NULL)) { GlobalFree(g); return; }
    EmptyClipboard();
    if (!SetClipboardData(CF_UNICODETEXT, g)) GlobalFree(g);
    CloseClipboard();
}

int32_t se_debut(void) {
    SetConsoleOutputCP(65001);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(CoCreateInstance(&C_UIA, NULL, CLSCTX_INPROC_SERVER, &I_UIA, (void **)&uia))) return 0;
#ifdef SESAME_ESSAI
    f8 = CreateEventW(NULL, FALSE, FALSE, L"Local\\SesameEssai");
    oui_essai = CreateEventW(NULL, FALSE, FALSE, L"Local\\SesameEssaiOui");
#else
    f8 = CreateEventW(NULL, FALSE, FALSE, NULL);
#endif
    HANDLE pret = CreateEventW(NULL, TRUE, FALSE, NULL);
    HANDLE fil = CreateThread(NULL, 0, ecoute, pret, 0, NULL);
    WaitForSingleObject(pret, 3000);
    if (!fil || WaitForSingleObject(fil, 0) == WAIT_OBJECT_0) return 0;
    WNDCLASSW c = {.lpfnWndProc = proc, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"Sesame"};
    RegisterClassW(&c);
    RECT z; SystemParametersInfoW(SPI_GETWORKAREA, 0, &z, 0);
    int l = px(400), h = px(152);
    fen = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"Sesame", L"S\u00e9same", WS_POPUP,
                          z.right - l - px(20), z.bottom - h - px(20), l, h, NULL, NULL, c.hInstance, NULL);
    if (!fen) return 0;
    int rond = 2; // DWMWCP_ROUND
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    HRESULT(WINAPI * attr)(HWND, DWORD, const void *, DWORD) = dwm ? (void *)GetProcAddress(dwm, "DwmSetWindowAttribute") : NULL;
    if (attr) attr(fen, 33, &rond, sizeof rond);
    return 1;
}

void se_bouton(const wchar_t *t) { wcsncpy_s(bouton, 64, t, _TRUNCATE); }

void se_dire(const wchar_t *t, const wchar_t *c, int32_t ton) {
    wcsncpy_s(titre, 128, t, _TRUNCATE);
    wcsncpy_s(corps, 400, c, _TRUNCATE);
    trait_ = ton == 1 ? RGB(110, 210, 150) : ton == 2 ? RGB(240, 170, 80) : RGB(150, 120, 255);
    InvalidateRect(fen, NULL, TRUE);
    SetWindowPos(fen, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    UpdateWindow(fen);
}

// 1 = F8, 2 = bouton Oui, 0 = délai passé, -1 = croix cliquée.
int32_t se_attendre(uint32_t ms) {
    ULONGLONG fin = GetTickCount64() + ms;
    for (;;) {
        ULONGLONG t = GetTickCount64();
        if (t >= fin) return 0;
        DWORD reste = (DWORD)(fin - t);
#ifdef SESAME_ESSAI
        if (reste > 100) reste = 100;
#endif
        DWORD r = MsgWaitForMultipleObjects(1, &f8, FALSE, reste, QS_ALLINPUT);
        if (r == WAIT_OBJECT_0) return 1;
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        if (fermee) return -1;
#ifdef SESAME_ESSAI
        if (WaitForSingleObject(oui_essai, 0) == WAIT_OBJECT_0) oui = 1;
#endif
        if (oui) { oui = 0; return 2; }
    }
}

// ---- Le champ sous le curseur
static IUIAutomationElement *sous_le_curseur(void) {
    IUIAutomationElement *e = NULL;
#ifdef SESAME_ESSAI
    // Essai sur un bureau caché : Windows n'y donne pas de curseur global, on le cherche dans la fenêtre d'essai.
    const wchar_t *v = _wgetenv(L"SESAME_FENETRE");
    IUIAutomationElement *racine = NULL;
    if (v && SUCCEEDED(IUIAutomation_ElementFromHandle(uia, (UIA_HWND)(intptr_t)_wcstoui64(v, NULL, 10), &racine)) && racine) {
        VARIANT vrai; VariantInit(&vrai); vrai.vt = VT_BOOL; vrai.boolVal = VARIANT_TRUE;
        VARIANT edit; VariantInit(&edit); edit.vt = VT_I4; edit.lVal = UIA_EditControlTypeId;
        IUIAutomationCondition *a = NULL, *b = NULL, *ab = NULL;
        IUIAutomation_CreatePropertyCondition(uia, UIA_HasKeyboardFocusPropertyId, vrai, &a);
        IUIAutomation_CreatePropertyCondition(uia, UIA_ControlTypePropertyId, edit, &b);
        IUIAutomation_CreateAndCondition(uia, a, b, &ab);
        IUIAutomationElement_FindFirst(racine, TreeScope_Descendants, ab, &e);
        IUIAutomationCondition_Release(a); IUIAutomationCondition_Release(b); IUIAutomationCondition_Release(ab);
        IUIAutomationElement_Release(racine);
    }
#else
    IUIAutomation_GetFocusedElement(uia, &e);
#endif
    return e;
}

static int32_t adresse(IUIAutomationElement *depart, uint16_t *sortie, size_t cap) {
    IUIAutomationTreeWalker *m = NULL;
    if (FAILED(IUIAutomation_get_RawViewWalker(uia, &m)) || !m) return 0;
    IUIAutomationElement *e = depart;
    IUIAutomationElement_AddRef(e);
    int32_t n = 0;
    for (int i = 0; e && i < 200; i++) {
        CONTROLTYPEID t = 0;
        IUIAutomationElement_get_CurrentControlType(e, &t);
        if (t == UIA_DocumentControlTypeId) {
            IUIAutomationValuePattern *v = NULL; BSTR s = NULL;
            IUIAutomationElement_GetCurrentPatternAs(e, UIA_ValuePatternId, &I_VAL, (void **)&v);
            if (v) {
                if (SUCCEEDED(IUIAutomationValuePattern_get_CurrentValue(v, &s)) && s) {
                    size_t l = SysStringLen(s);
                    if (l && l < cap) { memcpy(sortie, s, l * 2); n = (int32_t)l; }
                    SysFreeString(s);
                }
                IUIAutomationValuePattern_Release(v);
            }
            break; // le document le plus proche, jamais un parent : c'est lui qui recevra le mot de passe
        }
        IUIAutomationElement *p = NULL;
        IUIAutomationTreeWalker_GetParentElement(m, e, &p);
        IUIAutomationElement_Release(e);
        e = p;
    }
    if (e) IUIAutomationElement_Release(e);
    IUIAutomationTreeWalker_Release(m);
    return n;
}

// > 0 : longueur de l'adresse de la page ; -1 pas un champ de mot de passe ; -2 page introuvable.
int32_t se_champ(uint16_t *sortie, size_t cap) {
    int32_t r = -1;
    // Le navigateur ne montre sa page aux outils qu'après une première demande : quelques essais.
    for (int i = 0; i < 8; i++) {
        if (i) Sleep(250);
        if (champ) { IUIAutomationElement_Release(champ); champ = NULL; }
        IUIAutomationElement *e = sous_le_curseur();
        if (!e) continue;
        BOOL secret = FALSE;
        IUIAutomationElement_get_CurrentIsPassword(e, &secret);
        if (!secret) { IUIAutomationElement_Release(e); r = -1; continue; }
        int32_t n = adresse(e, sortie, cap);
        if (n <= 0) { IUIAutomationElement_Release(e); r = -2; continue; }
        champ = e;
        return n;
    }
    return r;
}

// ---- Après « Oui » : tous les champs de mot de passe des pages affichées dans les navigateurs.
#define MAXI 16
static IUIAutomationElement *trouves[MAXI];
static int nb, onglet_n;
static const wchar_t *cherche_onglet;
static IUIAutomationElement *onglet;
static BOOL CALLBACK fenetre(HWND h, LPARAM l) {
    wchar_t n[64], c[MAX_PATH]; DWORD pid = 0, k = MAX_PATH;
    if (!IsWindowVisible(h) || IsIconic(h) || !GetClassNameW(h, n, 64) || wcscmp(n, L"Chrome_WidgetWin_1")) return TRUE;
    GetWindowThreadProcessId(h, &pid);
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return TRUE;
    BOOL lu = QueryFullProcessImageNameW(p, 0, c, &k);
    CloseHandle(p);
    const wchar_t *f = lu ? wcsrchr(c, L'\\') : NULL;
    if (!f || (_wcsicmp(f, L"\\brave.exe") && _wcsicmp(f, L"\\chrome.exe") && _wcsicmp(f, L"\\msedge.exe") && _wcsicmp(f, L"\\fae.exe"))) return TRUE;
    IUIAutomationElement *r = NULL; IUIAutomationElementArray *a = NULL; int q = 0;
    if (FAILED(IUIAutomation_ElementFromHandle(uia, (UIA_HWND)h, &r)) || !r) return TRUE;
    IUIAutomationElement_FindAll(r, TreeScope_Descendants, (IUIAutomationCondition *)l, &a);
    if (a) {
        IUIAutomationElementArray_get_Length(a, &q);
        for (int i = 0; cherche_onglet && i < q; i++) {
            IUIAutomationElement *e = NULL; BSTR s = NULL;
            if (FAILED(IUIAutomationElementArray_GetElement(a, i, &e)) || !e) continue;
            IUIAutomationElement_get_CurrentName(e, &s);
            if (s && wcsstr(s, cherche_onglet)) { onglet_n++; if (!onglet) { onglet = e; e = NULL; } }
            SysFreeString(s);
            if (e) IUIAutomationElement_Release(e);
        }
        for (int i = 0; !cherche_onglet && i < q && nb < MAXI; i++) if (SUCCEEDED(IUIAutomationElementArray_GetElement(a, i, &trouves[nb])) && trouves[nb]) nb++;
        IUIAutomationElementArray_Release(a);
    }
    IUIAutomationElement_Release(r);
    return TRUE;
}
// Met devant l'onglet qui porte ce titre, s'il n'y en a qu'un. 1 = fait.
int32_t se_onglet(const wchar_t *nom) {
    if (!nom[0]) return 0;
    VARIANT t; VariantInit(&t); t.vt = VT_I4; t.lVal = UIA_TabItemControlTypeId;
    IUIAutomationCondition *c = NULL;
    if (FAILED(IUIAutomation_CreatePropertyCondition(uia, UIA_ControlTypePropertyId, t, &c)) || !c) return 0;
    cherche_onglet = nom; onglet_n = 0;
    EnumWindows(fenetre, (LPARAM)c);
    cherche_onglet = NULL;
    IUIAutomationCondition_Release(c);
    int32_t fait = 0;
    if (onglet && onglet_n == 1) {
        IUIAutomationSelectionItemPattern *s = NULL; IUIAutomationInvokePattern *v = NULL;
        IUIAutomationElement_GetCurrentPatternAs(onglet, UIA_SelectionItemPatternId, &I_SEL, (void **)&s);
        if (s) { fait = SUCCEEDED(IUIAutomationSelectionItemPattern_Select(s)); IUIAutomationSelectionItemPattern_Release(s); }
        if (!fait) IUIAutomationElement_GetCurrentPatternAs(onglet, UIA_InvokePatternId, &I_INV, (void **)&v);
        if (v) { fait = SUCCEEDED(IUIAutomationInvokePattern_Invoke(v)); IUIAutomationInvokePattern_Release(v); }
    }
    if (onglet) { IUIAutomationElement_Release(onglet); onglet = NULL; }
    return fait;
}
// Une adresse par ligne, dans l'ordre des champs. Une page introuvable donne une ligne vide.
int32_t se_champs(uint16_t *sortie, size_t cap) {
    VARIANT vrai; VariantInit(&vrai); vrai.vt = VT_BOOL; vrai.boolVal = VARIANT_TRUE;
    IUIAutomationCondition *c = NULL;
    if (FAILED(IUIAutomation_CreatePropertyCondition(uia, UIA_IsPasswordPropertyId, vrai, &c)) || !c) return 0;
    while (nb) { nb--; IUIAutomationElement_Release(trouves[nb]); } // la macro lit son argument deux fois : pas de --nb dedans
    EnumWindows(fenetre, (LPARAM)c);
    IUIAutomationCondition_Release(c);
    size_t k = 0;
    for (int i = 0; i < nb; i++) {
        if (k + 1 >= cap) return 0;
        k += adresse(trouves[i], sortie + k, cap - k - 1);
        sortie[k++] = L'\n';
    }
    return (int32_t)k;
}
int32_t se_prendre(uint32_t i) {
    if (i >= (uint32_t)nb) return 0;
    if (champ) IUIAutomationElement_Release(champ);
    champ = trouves[i];
    IUIAutomationElement_AddRef(champ);
    return 1;
}

static int longueur(void) {
    IUIAutomationValuePattern *v = NULL; BSTR s = NULL; int n = -1;
    IUIAutomationElement_GetCurrentPatternAs(champ, UIA_ValuePatternId, &I_VAL, (void **)&v);
    if (!v) return -1;
    if (SUCCEEDED(IUIAutomationValuePattern_get_CurrentValue(v, &s))) { n = s ? (int)SysStringLen(s) : 0; SysFreeString(s); }
    IUIAutomationValuePattern_Release(v);
    return n;
}

// Écrit dans le champ contrôlé juste avant, et nulle part ailleurs. 1 = le champ a la bonne longueur.
int32_t se_remplir(const wchar_t *texte) {
    BOOL secret = FALSE;
    if (!champ || FAILED(IUIAutomationElement_get_CurrentIsPassword(champ, &secret)) || !secret) return 0;
    IUIAutomationValuePattern *v = NULL;
    IUIAutomationElement_GetCurrentPatternAs(champ, UIA_ValuePatternId, &I_VAL, (void **)&v);
    if (!v) return 0;
    BSTR s = SysAllocString(texte);
    HRESULT h = IUIAutomationValuePattern_SetValue(v, s);
    SecureZeroMemory(s, SysStringLen(s) * 2);
    SysFreeString(s);
    IUIAutomationValuePattern_Release(v);
    if (FAILED(h)) return 0;
    int voulu = (int)wcslen(texte);
    for (int i = 0; i < 12; i++) { if (longueur() == voulu) return 1; Sleep(100); }
    return 0;
}

// ---- Le coffre de Windows (Gestionnaire d'identification), chiffré pour la session Windows
int32_t se_garder(const wchar_t *cible, const wchar_t *compte, const wchar_t *secret) {
    CREDENTIALW c = {0};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = (wchar_t *)cible;
    c.UserName = (wchar_t *)compte;
    c.CredentialBlob = (BYTE *)secret;
    c.CredentialBlobSize = (DWORD)(wcslen(secret) * 2);
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&c, 0) ? 1 : 0;
}
// Longueur ; 0 = rien de gardé ; -1 = coffre illisible (ne surtout pas écrire par-dessus).
int32_t se_lire(const wchar_t *cible, uint16_t *sortie, size_t cap) {
    CREDENTIALW *c = NULL;
    if (!CredReadW(cible, CRED_TYPE_GENERIC, 0, &c)) return GetLastError() == ERROR_NOT_FOUND ? 0 : -1;
    size_t n = c->CredentialBlobSize / 2;
    int32_t r = -1;
    if (n && n < cap) { memcpy(sortie, c->CredentialBlob, n * 2); r = (int32_t)n; }
    SecureZeroMemory(c->CredentialBlob, c->CredentialBlobSize);
    CredFree(c);
    return r;
}
// Sites et comptes, jamais les mots de passe.
int32_t se_liste(uint16_t *sortie, size_t cap) {
    CREDENTIALW **c = NULL; DWORD n = 0; size_t k = 0;
    if (!CredEnumerateW(L"Sesame/*", 0, &n, &c)) return 0;
    for (DWORD i = 0; i < n; i++) {
        size_t l = wcslen(c[i]->TargetName);
        if (k + l + 1 >= cap) break;
        memcpy(sortie + k, c[i]->TargetName, l * 2); k += l; sortie[k++] = L'\n';
        SecureZeroMemory(c[i]->CredentialBlob, c[i]->CredentialBlobSize);
    }
    CredFree(c);
    return (int32_t)k;
}
