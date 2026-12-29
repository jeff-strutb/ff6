/* main.c: the release builder's Windows front end (Win32, common controls 6).
 *
 *   1 what to build for: Windows, or Android on ARM or x86-64
 *   2 the player's own two ROMs, one for each language, checked by MD5, and the folder to build into
 *   3 the build (core/build.c), with progress
 *   4 the result: the game's folder or the .apk, or what went wrong
 *
 * The game and the Android app are plain files in the payload folder beside it.
 *
 * Arguments fill in the choices for a scripted run, and --build starts it:
 *   --target windows|android|android-x86_64  --dest DIR  --rom-us FILE  --rom-jp FILE  --build
 * A scripted run quits when the build is done, its exit code 0 on success,
 * and writes its result to builder-result.txt beside the builder.
 * With --cli first it builds without a window (core/cli.c), saying how it goes where its output is
 * sent (a file or a pipe) or in the console it was started from. RB_SNAPSHOT=DIR writes each page the
 * window shows to DIR as a bitmap; without --build it goes through the first two by itself and quits. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <stdio.h>
#include <string.h>
#include "rb.h"

#define WM_RB_PROGRESS (WM_APP + 1)
#define WM_RB_CHECKED  (WM_APP + 2)
#define WM_RB_DONE     (WM_APP + 3)

enum { ID_DEST = 100, ID_NEXT, ID_BACK, ID_BUILD, ID_CANCEL, ID_SHOW, ID_PLAY, ID_DONE, ID_PICK_US, ID_PICK_JP, ID_TARGET };
#define BOTTOM 508                       /* the buttons' row */

static HWND s_wnd, s_bar, s_status, s_build, s_romtext[RB_ROMS], s_extrastext;
static HFONT s_font, s_bold, s_title, s_mono;
static HWND s_ctl[64];
static int s_nctl, s_page, s_target = RB_WINDOWS;
static wchar_t s_dest[MAX_PATH];
static wchar_t s_rom[RB_ROMS][MAX_PATH];
static int s_ok[RB_ROMS], s_checking[RB_ROMS], s_scripted;
static volatile int s_cancel;
static wchar_t s_status_text[256];
static double s_fraction;
static char s_err[1024], s_out[2048];
static int s_result;
static wchar_t s_snapshots[MAX_PATH];       /* RB_SNAPSHOT */

/* ---- UTF-8 <-> UTF-16 -------------------------------------------------------------------- */
static void to8(const wchar_t *w, char *out, int n) { WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL); }
static void to16(const char *s, wchar_t *out, int n) { MultiByteToWideChar(CP_UTF8, 0, s, -1, out, n); }

/* beside the builder */
void rb_host_payload(char *path, size_t n)
{
    wchar_t src[MAX_PATH], *s;
    GetModuleFileNameW(NULL, src, MAX_PATH);
    if ((s = wcsrchr(src, L'\\')) != NULL)
        *s = 0;
    swprintf(src + wcslen(src), MAX_PATH - wcslen(src), L"\\payload");
    to8(src, path, (int)n);
}

/* ---- layout ----------------------------------------------------------------------------------- */
static int dpi(int v) { return MulDiv(v, (int)GetDpiForWindow(s_wnd), 96); }

static void clear_page(void)
{
    int i;
    for (i = 0; i < s_nctl; i++)
        DestroyWindow(s_ctl[i]);
    s_nctl = 0;
    s_bar = s_status = s_build = s_romtext[RB_US] = s_romtext[RB_JP] = s_extrastext = NULL;
}

static HWND add(const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id, HFONT font)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, dpi(x), dpi(y), dpi(w), dpi(h), s_wnd,
                             (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    if (s_nctl < 64)
        s_ctl[s_nctl++] = c;
    return c;
}

static HWND text(const wchar_t *s, int x, int y, int w, int h, HFONT f) { return add(L"STATIC", s, SS_LEFT | SS_NOPREFIX, x, y, w, h, 0, f); }
static HWND button(const wchar_t *s, int x, int y, int w, int id, int def)
{
    return add(L"BUTTON", s, WS_TABSTOP | (def ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), x, y, w, 28, id, s_font);
}

/* ---- pages --------------------------------------------------------------------------------- */
static HWND choice(int target, int y, int first)
{
    wchar_t t[512];
    HWND c;
    to16(rb_target_title(target), t, 512);
    c = add(L"BUTTON", t, WS_TABSTOP | BS_AUTORADIOBUTTON | (first ? WS_GROUP : 0), 24, y, 540, 24, ID_TARGET + target, s_bold);
    SendMessageW(c, BM_SETCHECK, target == s_target ? BST_CHECKED : BST_UNCHECKED, 0);
    to16(rb_target_what(target), t, 512);
    text(t, 44, y + 26, 520, 40, s_font);
    return c;
}

static void page_shown(void);

static void page_intro(void)
{
    HWND chosen = NULL;
    int k[RB_TARGETS], n = rb_targets(k), i;
    s_page = 1;
    clear_page();
    text(L"Final Fantasy VI Builder", 24, 20, 540, 32, s_title);
    text(L"Final Fantasy VI Builder makes a native build of Final Fantasy VI (Super Nintendo, 1994) from your own "
         L"copies of it: the game as C, in English and in Japanese, compiled for your device, with nothing emulated. "
         L"Choose what to build it for.", 24, 60, 540, 62, s_font);
    for (i = 0; i < n; i++) {
        HWND c = choice(k[i], 130 + 80 * i, i == 0);
        if (k[i] == s_target)
            chosen = c;
    }
    text(L"It needs your ROMs of the American and the Japanese cartridge once, to build.", 24, 140 + 80 * n, 540, 24, s_font);
    SetWindowLongPtrW(button(L"Continue", 464, BOTTOM, 100, ID_NEXT, 1), GWL_STYLE,
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_GROUP | BS_DEFPUSHBUTTON);
    SetFocus(chosen);
    page_shown();
}

static void update_build(void)
{
    if (s_build)
        EnableWindow(s_build, s_ok[RB_US] && s_ok[RB_JP] && !s_checking[RB_US] && !s_checking[RB_JP]);
}

static void start_check(int which, const wchar_t *path);

#define NO_EXTRAS L"Looked for once the American ROM is chosen"

static void page_rom(void)
{
    int y = 140, v;
    s_page = 2;
    clear_page();
    text(L"Your copies of the game", 24, 20, 540, 32, s_title);
    text(L"The game's data is copyrighted, so the builder cannot include it. Provide a ROM of both cartridges (.sfc, or .smc "
         L"with a copier's header), the American one for English and the Japanese one for Japanese: the game has both languages, "
         L"and its pause screen changes between them. The build takes the game's data from the ROMs; their code is not used.", 24, 58, 540, 74, s_font);
    for (v = 0; v < RB_ROMS; v++) {
        wchar_t t[160];
        swprintf(t, 160, L"%hs: %hs", rb_roms[v].language, rb_roms[v].dump);
        text(t, 24, y, 430, 22, s_bold);
        button(L"Choose...", 464, y - 3, 100, ID_PICK_US + v, 0);
        swprintf(t, 160, L"MD5  %hs", rb_roms[v].md5);
        text(t, 24, y + 25, 430, 18, s_mono);
        s_romtext[v] = text(s_rom[v][0] ? L"" : L"No file chosen", 24, y + 43, 540, 66, s_mono);
        y += 116;
    }
    text(L"From the folder of the American ROM, if you have them:", 24, y, 540, 22, s_bold);
    s_extrastext = text(NO_EXTRAS, 24, y + 24, 540, 62, s_font);
    y += 92;
    text(L"Build into:", 24, y + 4, 100, 22, s_bold);
    add(L"STATIC", s_dest, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS, 124, y + 5, 330, 20, 0, s_mono);
    button(L"Choose...", 464, y - 1, 100, ID_DEST, 0);
    button(L"Back", 352, BOTTOM, 100, ID_BACK, 0);
    s_build = button(L"Build", 464, BOTTOM, 100, ID_BUILD, 1);
    for (v = 0; v < RB_ROMS; v++)
        if (s_rom[v][0])
            start_check(v, s_rom[v]);
    update_build();
    page_shown();
}

static void page_build(void)
{
    s_page = 3;
    clear_page();
    {
        wchar_t t[128];
        swprintf(t, 128, L"Building " RB_PRODUCT L" for %hs", rb_target_name(s_target));
        text(t, 24, 20, 540, 32, s_title);
    }
    s_bar = add(PROGRESS_CLASSW, L"", 0, 24, 80, 540, 22, 0, s_font);
    SendMessageW(s_bar, PBM_SETRANGE32, 0, 1000);
    s_status = text(L"Starting", 24, 112, 540, 44, s_font);
    button(L"Cancel", 464, BOTTOM, 100, ID_CANCEL, 0);
    page_shown();
}

static void page_result(void)
{
    wchar_t t[2048];
    s_page = 4;
    clear_page();
    if (s_result) {
        text(L"" RB_PRODUCT L" is ready", 24, 20, 540, 32, s_title);
        text(L"The build is complete. It carries everything it needs, so your ROMs are no longer required to play.",
             24, 60, 540, 40, s_font);
        to16(s_out, t, 2048);
        add(L"STATIC", t, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS, 24, 110, 540, 22, 0, s_mono);
        if (rb_is_android(s_target)) {
            text(L"Copy the .apk to your phone or tablet and open it there; Android asks once whether to allow "
                 L"installing from where you opened it. There it is called " RB_LABEL L".", 24, 150, 540, 40, s_font);
            text(L"It is signed with a key of your own, made the first time and kept in %APPDATA%\\Final Fantasy VI Builder: "
                 L"builds from this PC install over each other and keep your saves. To go on from another computer, copy that "
                 L"folder there. Removing the app deletes its saves.", 24, 200, 540, 80, s_font);
        } else {
            text(L"It opens in full screen; Alt+Enter or F11 switches to a window and back. Game controllers work as they are "
                 L"connected, one for each of two players. On the keyboard, the arrows move, X confirms, Z cancels, S opens the "
                 L"menu and Escape pauses; the pause screen shows every key and button and changes them, and the language too.", 24, 150, 540, 76, s_font);
            text(L"Your saves and settings are in %APPDATA%\\" RB_SAVES L"; building again keeps them.", 24, 236, 540, 40, s_font);
            button(L"Play", 464, BOTTOM, 100, ID_PLAY, 1);
        }
        button(L"Open Folder", rb_is_android(s_target) ? 464 : 352, BOTTOM, 100, ID_SHOW, rb_is_android(s_target));
        button(L"Done", rb_is_android(s_target) ? 352 : 240, BOTTOM, 100, ID_DONE, 0);
    } else {
        text(L"The build did not finish", 24, 20, 540, 32, s_title);
        to16(s_err[0] ? s_err : "The build failed.", t, 2048);
        text(t, 24, 64, 540, 120, s_font);
        button(L"Quit", 352, BOTTOM, 100, ID_DONE, 0);
        button(L"Back", 464, BOTTOM, 100, ID_BACK, 1);
    }
    page_shown();
}

/* ---- RB_SNAPSHOT: each page to a file, then on to the next, or the end ------------------------------ */
static void snapshot(void)
{
    static int n;
    wchar_t path[MAX_PATH * 2];
    RECT r;
    HDC dc = GetDC(s_wnd), mem = CreateCompatibleDC(dc);
    HBITMAP bm;
    HGDIOBJ old;
    BITMAPFILEHEADER fh = { 0x4D42, 0, 0, 0, sizeof fh + sizeof(BITMAPINFOHEADER) };
    BITMAPINFOHEADER ih = { sizeof ih, 0, 0, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
    void *px;
    FILE *f;
    GetClientRect(s_wnd, &r);
    bm = CreateCompatibleBitmap(dc, r.right, r.bottom);
    old = SelectObject(mem, bm);
    PrintWindow(s_wnd, mem, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
    ih.biWidth = r.right;
    ih.biHeight = r.bottom;
    ih.biSizeImage = (DWORD)(r.right * r.bottom * 4);
    fh.bfSize = fh.bfOffBits + ih.biSizeImage;
    px = calloc(1, ih.biSizeImage);
    SelectObject(mem, old);
    swprintf(path, MAX_PATH * 2, L"%ls\\page%02d.bmp", s_snapshots, ++n);
    if (px && GetDIBits(dc, bm, 0, (UINT)r.bottom, px, (BITMAPINFO *)&ih, DIB_RGB_COLORS) && (f = _wfopen(path, L"wb")) != NULL) {
        fwrite(&fh, sizeof fh, 1, f);
        fwrite(&ih, sizeof ih, 1, f);
        fwrite(px, ih.biSizeImage, 1, f);
        fclose(f);
    }
    free(px);
    DeleteObject(bm);
    DeleteDC(mem);
    ReleaseDC(s_wnd, dc);
}

static void CALLBACK snapshot_due(HWND w, UINT m, UINT_PTR id, DWORD t)
{
    (void)m, (void)t;
    if (s_checking[RB_US] || s_checking[RB_JP])
        return;                             /* (a ROM's lines are to come: the timer goes on) */
    KillTimer(w, id);
    snapshot();
    if (s_page == 4 && s_scripted)
        PostQuitMessage(s_result ? 0 : 1);
    else if (s_page == 1 && !s_scripted)
        page_rom();
    else if (s_page == 2 && !s_scripted)
        DestroyWindow(w);
}

static void page_shown(void)
{
    if (s_snapshots[0])
        SetTimer(s_wnd, 1, 400, snapshot_due);
}

/* ---- checks ------------------------------------------------------------------------------ */
typedef struct check_job { int which; wchar_t path[MAX_PATH]; rb_check c; } check_job;

static DWORD WINAPI check_thread(LPVOID p)
{
    check_job *j = (check_job *)p;
    char path[MAX_PATH * 3];
    to8(j->path, path, sizeof path);
    rb_check_rom(path, j->which, &j->c);
    PostMessageW(s_wnd, WM_RB_CHECKED, 0, (LPARAM)j);
    return 0;
}

static void start_check(int which, const wchar_t *path)
{
    check_job *j = calloc(1, sizeof *j);
    HANDLE h;
    j->which = which;
    wcsncpy(j->path, path, MAX_PATH - 1);
    if (s_rom[which] != path)
        wcsncpy(s_rom[which], path, MAX_PATH - 1);
    s_ok[which] = 0;
    if (s_romtext[which]) {
        wchar_t t[MAX_PATH + 32];
        swprintf(t, MAX_PATH + 32, L"%ls: checking...", wcsrchr(path, L'\\') ? wcsrchr(path, L'\\') + 1 : path);
        SetWindowTextW(s_romtext[which], t);
    }
    s_checking[which]++;
    update_build();
    h = CreateThread(NULL, 0, check_thread, j, 0, NULL);
    if (h)
        CloseHandle(h);
}

static void checked(check_job *j)
{
    int which = j->which;
    s_checking[which]--;
    if (!wcscmp(j->path, s_rom[which])) {
        wchar_t t[1024];
        const wchar_t *name = wcsrchr(j->path, L'\\') ? wcsrchr(j->path, L'\\') + 1 : j->path;
        s_ok[which] = j->c.ok;
        swprintf(t, 1024, L"%ls\r\nYour file's MD5  %hs  %ls%ls%hs", name, j->c.md5,
                 j->c.ok ? L"\x2713 matches" : L"\x2717 does not match", j->c.note[0] ? L"\r\n" : L"", j->c.note);
        if (s_romtext[which]) {
            SetWindowTextW(s_romtext[which], t);
            InvalidateRect(s_romtext[which], NULL, TRUE);
        }
        if (s_extrastext && which == RB_US) {
            to16(j->c.extras, t, 1024);
            SetWindowTextW(s_extrastext, j->c.ok ? t : NO_EXTRAS);
        }
    }
    free(j);
    update_build();
}

/* ---- pickers ---------------------------------------------------------------------------------- */
static int pick(int folder, wchar_t *out, const wchar_t *filter_name, const wchar_t *filter)
{
    IFileOpenDialog *d;
    IShellItem *it;
    PWSTR p;
    int ok = 0;
    if (FAILED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&d)))
        return 0;
    if (folder) {
        DWORD o;
        IFileOpenDialog_GetOptions(d, &o);
        IFileOpenDialog_SetOptions(d, o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    } else {
        COMDLG_FILTERSPEC f[2] = { { filter_name, filter }, { L"All files", L"*.*" } };
        IFileOpenDialog_SetFileTypes(d, 2, f);
    }
    if (SUCCEEDED(IFileOpenDialog_Show(d, s_wnd)) && SUCCEEDED(IFileOpenDialog_GetResult(d, &it))) {
        if (SUCCEEDED(IShellItem_GetDisplayName(it, SIGDN_FILESYSPATH, &p))) {
            wcsncpy(out, p, MAX_PATH - 1);
            out[MAX_PATH - 1] = 0;
            CoTaskMemFree(p);
            ok = 1;
        }
        IShellItem_Release(it);
    }
    IFileOpenDialog_Release(d);
    return ok;
}

/* ---- the build ------------------------------------------------------------------------------- */
static void progress(void *ctx, double f, const char *s)
{
    (void)ctx;
    s_fraction = f;
    if (s)
        to16(s, s_status_text, 256);
    PostMessageW(s_wnd, WM_RB_PROGRESS, 0, 0);
}

static DWORD WINAPI build_thread(LPVOID p)
{
    rb_job job = { 0 };
    char dest[MAX_PATH * 3], us[MAX_PATH * 3], jp[MAX_PATH * 3];
    (void)p;
    to8(s_dest, dest, sizeof dest);
    to8(s_rom[RB_US], us, sizeof us);
    to8(s_rom[RB_JP], jp, sizeof jp);
    job.target = s_target;
    job.dest_dir = dest;
    job.rom[RB_US] = us;
    job.rom[RB_JP] = jp;
    s_err[0] = 0;
    s_result = rb_build(&job, progress, NULL, &s_cancel, s_err, sizeof s_err);
    rb_output_path(&job, s_out, sizeof s_out);
    PostMessageW(s_wnd, WM_RB_DONE, 0, 0);
    return 0;
}

static void build(void)
{
    rb_job job = { 0 };
    char dest[MAX_PATH * 3], out[2048];
    wchar_t msg[4096], o16[2048];
    int ours = 0;
    HANDLE h;
    to8(s_dest, dest, sizeof dest);
    job.target = s_target;
    job.dest_dir = dest;
    if (rb_output_exists(&job, &ours)) {
        rb_output_path(&job, out, sizeof out);
        to16(out, o16, 2048);
        if (!ours) {
            swprintf(msg, 4096, L"%ls already exists and was not made by Final Fantasy VI Builder, so it will not be replaced. "
                                L"Move it away or choose another folder.", o16);
            if (s_scripted) {
                to8(msg, s_err, sizeof s_err);
                s_result = 0;
                PostMessageW(s_wnd, WM_RB_DONE, 0, 0);
            } else {
                MessageBoxW(s_wnd, msg, L"Final Fantasy VI Builder", MB_ICONWARNING | MB_OK);
            }
            return;
        }
        swprintf(msg, 4096, L"An earlier build is at %ls.\r\n\r\nReplace it? Your saves and settings are kept: "
                            L"they are %ls, not in the build.", o16,
                 rb_is_android(s_target) ? L"with the app on your device" : L"in your AppData folder");
        if (!s_scripted && MessageBoxW(s_wnd, msg, L"Final Fantasy VI Builder", MB_ICONQUESTION | MB_YESNO) != IDYES)
            return;
    }
    s_cancel = 0;
    page_build();
    h = CreateThread(NULL, 0, build_thread, NULL, 0, NULL);
    if (h)
        CloseHandle(h);
}

/* a scripted run's result, beside the builder */
static void scripted_result(void)
{
    wchar_t p[MAX_PATH], *s;
    FILE *f;
    GetModuleFileNameW(NULL, p, MAX_PATH);
    if ((s = wcsrchr(p, L'\\')) != NULL)
        wcscpy(s + 1, L"builder-result.txt");
    if ((f = _wfopen(p, L"w")) != NULL) {
        fprintf(f, "%s: %s\n", s_result ? "built" : "failed", s_result ? s_out : s_err);
        fclose(f);
    }
}

/* ---- the window ------------------------------------------------------------------------------ */
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        HWND c = (HWND)lp;
        SetBkMode(dc, TRANSPARENT);
        for (int v = 0; v < RB_ROMS; v++)
            if (c == s_romtext[v] && s_rom[v][0] && !s_checking[v])
                SetTextColor(dc, s_ok[v] ? RGB(0, 128, 0) : RGB(192, 0, 0));
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }
    case WM_COMMAND:
        if (LOWORD(wp) >= ID_TARGET && LOWORD(wp) < ID_TARGET + RB_TARGETS) {
            s_target = LOWORD(wp) - ID_TARGET;
            return 0;
        }
        switch (LOWORD(wp)) {
        case ID_DEST:
            if (pick(1, s_dest, NULL, NULL))
                page_rom();
            break;
        case ID_NEXT: page_rom(); break;
        case ID_BACK: if (s_page == 4) page_rom(); else page_intro(); break;
        case ID_PICK_US: case ID_PICK_JP: {
            wchar_t p[MAX_PATH];
            if (pick(0, p, L"SNES ROM (*.sfc;*.smc)", L"*.sfc;*.smc"))
                start_check(LOWORD(wp) - ID_PICK_US, p);
            break;
        }
        case ID_BUILD: build(); break;
        case ID_CANCEL:
            s_cancel = 1;
            EnableWindow((HWND)lp, FALSE);
            if (s_status)
                SetWindowTextW(s_status, L"Stopping...");
            break;
        case ID_SHOW: case ID_PLAY: {
            wchar_t o[2048], exe[2200];
            to16(s_out, o, 2048);
            if (LOWORD(wp) == ID_SHOW) {
                if (rb_is_android(s_target)) {             /* the .apk, chosen in its folder */
                    swprintf(exe, 2200, L"/select,\"%ls\"", o);
                    ShellExecuteW(w, NULL, L"explorer.exe", exe, NULL, SW_SHOWNORMAL);
                } else {
                    ShellExecuteW(w, L"open", o, NULL, NULL, SW_SHOWNORMAL);
                }
            } else {
                swprintf(exe, 2200, L"%ls\\ff6.exe", o);
                ShellExecuteW(w, L"open", exe, NULL, o, SW_SHOWNORMAL);
            }
            break;
        }
        case ID_DONE: DestroyWindow(w); break;
        }
        return 0;
    case WM_RB_CHECKED:
        checked((check_job *)lp);
        return 0;
    case WM_RB_PROGRESS:
        if (s_bar) {
            SendMessageW(s_bar, PBM_SETPOS, (WPARAM)(s_fraction * 1000), 0);
            if (!s_cancel)
                SetWindowTextW(s_status, s_status_text);
        }
        return 0;
    case WM_RB_DONE:
        page_result();
        if (s_scripted) {
            scripted_result();
            if (!s_snapshots[0])                        /* (else the page is to be pictured first) */
                PostQuitMessage(s_result ? 0 : 1);
        }
        return 0;
    case WM_CLOSE:
        if (s_page == 3) {                              /* stop the build first; it cleans up after itself */
            s_cancel = 1;
            return 0;
        }
        DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

/* --cli: the arguments in UTF-8, and somewhere for what is said */
static int cli(int argc, LPWSTR *argv)
{
    char **a = calloc((size_t)argc + 1, sizeof *a);
    HANDLE o = GetStdHandle(STD_OUTPUT_HANDLE);
    int i;
    if (!a)
        return 1;
    for (i = 0; i < argc; i++) {
        size_t n = wcslen(argv[i]) * 3 + 1;
        if ((a[i] = malloc(n)) == NULL)
            return 1;
        to8(argv[i], a[i], (int)n);
    }
    if ((!o || o == INVALID_HANDLE_VALUE || GetFileType(o) == FILE_TYPE_UNKNOWN) && AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
    i = rb_cli(argc, a);
    fflush(stdout);
    fflush(stderr);
    return i;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    WNDCLASSW wc = { 0 };
    NONCLIENTMETRICSW ncm;
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES };
    LOGFONTW lf;
    RECT r = { 0, 0, 588, BOTTOM + 48 };
    MSG msg;
    PWSTR docs;
    UINT d;
    int quit = 0;
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    (void)prev, (void)cmd;
    if (argv && argc > 1 && !wcscmp(argv[1], L"--cli"))
        return cli(argc, argv);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    InitCommonControlsEx(&icc);
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_Documents, 0, NULL, &docs))) {
        swprintf(s_dest, MAX_PATH, L"%ls\\Games", docs);
        CoTaskMemFree(docs);
    }
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"FinalFantasyVIBuilder";
    RegisterClassW(&wc);
    s_wnd = CreateWindowExW(0, L"FinalFantasyVIBuilder", L"Final Fantasy VI Builder", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                            CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, NULL, NULL, inst, NULL);
    d = GetDpiForWindow(s_wnd);
    r.right = MulDiv(r.right, (int)d, 96);
    r.bottom = MulDiv(r.bottom, (int)d, 96);
    AdjustWindowRectExForDpi(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE, 0, d);
    SetWindowPos(s_wnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);
    memset(&ncm, 0, sizeof ncm);
    ncm.cbSize = sizeof ncm;
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0, d);
    s_font = CreateFontIndirectW(&ncm.lfMessageFont);
    lf = ncm.lfMessageFont;
    lf.lfWeight = FW_SEMIBOLD;
    s_bold = CreateFontIndirectW(&lf);
    lf.lfHeight = MulDiv(lf.lfHeight, 3, 2);
    s_title = CreateFontIndirectW(&lf);
    lf = ncm.lfMessageFont;
    wcscpy(lf.lfFaceName, L"Consolas");
    s_mono = CreateFontIndirectW(&lf);
    {
        int i, known = 1;
        for (i = 1; argv && i < argc; i++) {
            const wchar_t *k = argv[i], *v = i + 1 < argc ? argv[i + 1] : L"";
            if (!wcscmp(k, L"--build")) { s_scripted = 1; continue; }
            if (!wcscmp(k, L"--dest")) wcsncpy(s_dest, v, MAX_PATH - 1);
            else if (!wcscmp(k, L"--rom-us")) wcsncpy(s_rom[RB_US], v, MAX_PATH - 1);
            else if (!wcscmp(k, L"--rom-jp")) wcsncpy(s_rom[RB_JP], v, MAX_PATH - 1);
            else if (!wcscmp(k, L"--target")) {
                char name[64];
                to8(v, name, sizeof name);
                s_target = rb_target_arg(name);
                if (s_target < 0) {
                    known = 0;
                    s_target = RB_WINDOWS;
                }
            }
            else continue;
            i++;
        }
        LocalFree(argv);
        if (GetEnvironmentVariableW(L"RB_SNAPSHOT", s_snapshots, MAX_PATH) >= MAX_PATH)
            s_snapshots[0] = 0;
        page_intro();
        ShowWindow(s_wnd, show);
        if (s_scripted) {                  /* a scripted run: the ROMs are checked here, before their page is */
            int good = known;
            if (!known)
                snprintf(s_err, sizeof s_err, "this builder does not build for that --target");
            for (i = 0; good && i < RB_ROMS; i++) {
                char rom[MAX_PATH * 3];
                rb_check c;
                to8(s_rom[i], rom, sizeof rom);
                good = rb_check_rom(rom, i, &c);
                if (!good)
                    snprintf(s_err, sizeof s_err, "%s", s_rom[i][0] ? c.note : i == RB_US ? "no --rom-us given" : "no --rom-jp given");
            }
            if (good) {
                page_rom();
                build();
            } else {
                PostMessageW(s_wnd, WM_RB_DONE, 0, 0);
            }
        }
    }
    while ((quit = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        if (!IsDialogMessageW(s_wnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return (int)msg.wParam;
}
