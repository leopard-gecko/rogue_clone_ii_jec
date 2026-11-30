/* Native Win32 implementation of Clone II's md_* interfaces.
 * PDCursesMod VT owns the display. No ConsoleHost-specific backend. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <wchar.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#ifdef MOUSE_MOVED
#undef MOUSE_MOVED
#endif
#define RC2_WIN_INTERNAL
#include "../rogue.h"
extern boolean wizard, interrupted, cant_int, init_curses, score_only;
static int direct_launch;
static int idle_command;
static volatile LONG emergency_requested;
static DWORD original_output_mode;
static int have_output_mode;

static UINT old_in_cp, old_out_cp;
static int signals_enabled = 1;
static unsigned char pending[4];
static int pending_count, pending_at;
static unsigned int high_surrogate, up_high, last_down;
static int last_text_mode = -1;
static WORD repeats;
static int repeat_key;

static wchar_t *wide(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0);
    wchar_t *p;
    if (!n) { errno = EINVAL; return NULL; }
    p = malloc((size_t)n * sizeof(*p));
    if (!p) { errno = ENOMEM; return NULL; }
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, p, n)) {
        free(p); errno = EINVAL; return NULL;
    }
    return p;
}

static char *utf8(const wchar_t *s)
{
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s, -1, NULL, 0, NULL, NULL);
    char *p;
    if (!n) return NULL;
    p = malloc((size_t)n);
    if (!p) return NULL;
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s, -1, p, n, NULL, NULL)) {
        free(p); return NULL;
    }
    return p;
}

/* VT only. Temporarily enable VT processing when needed, including after
 * endwin(). Never leave the shell's output mode changed by these writes. */
static int vt_write(const char *s)
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode, written;
    int changed, ok;
    if (!GetConsoleMode(h, &mode)) return 0;
    changed = !(mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    if (changed && !SetConsoleMode(h, mode | ENABLE_PROCESSED_OUTPUT |
                                   ENABLE_VIRTUAL_TERMINAL_PROCESSING)) return 0;
    fflush(stdout);
    ok = WriteFile(h, s, (DWORD)strlen(s), &written, NULL) && written == strlen(s);
    if (changed) SetConsoleMode(h, mode);
    return ok;
}

static int shell_name(const wchar_t *s)
{
    static const wchar_t *names[] = {L"cmd.exe", L"powershell.exe", L"pwsh.exe",
        L"bash.exe", L"sh.exe", L"mintty.exe", L"wsl.exe", L"zsh.exe",
        L"fish.exe", L"nu.exe"};
    size_t i;
    for (i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
        if (!lstrcmpiW(s, names[i])) return 1;
    return 0;
}

static int detect_direct_launch(void)
{
    DWORD pids[64], n, i, parent = 0, self = GetCurrentProcessId();
    HANDLE snap;
    PROCESSENTRY32W e;
    int kind = 0, shell = 0;
    n = GetConsoleProcessList(pids, 64);
    if (!n || n > 64) return 0;
    snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    memset(&e, 0, sizeof(e)); e.dwSize = sizeof(e);
    if (Process32FirstW(snap, &e)) do {
        if (e.th32ProcessID == self) parent = e.th32ParentProcessID;
        if (shell_name(e.szExeFile)) for (i = 0; i < n; ++i)
            if (pids[i] == e.th32ProcessID) shell = 1;
    } while (Process32NextW(snap, &e));
    if (Process32FirstW(snap, &e)) do {
        if (e.th32ProcessID != parent) continue;
        if (shell_name(e.szExeFile)) kind = -1;
        else if (!lstrcmpiW(e.szExeFile, L"explorer.exe") ||
                 !lstrcmpiW(e.szExeFile, L"WindowsTerminal.exe") ||
                 !lstrcmpiW(e.szExeFile, L"WindowsTerminalPreview.exe") ||
                 !lstrcmpiW(e.szExeFile, L"OpenConsole.exe") ||
                 !lstrcmpiW(e.szExeFile, L"wt.exe")) kind = 1;
        break;
    } while (Process32NextW(snap, &e));
    CloseHandle(snap);
    return !shell && kind >= 0 && (kind == 1 || (n == 1 && pids[0] == self));
}

int rc2_win_resize_retry(void)
{
    if (!direct_launch) return 0;
    (void)vt_write("\033[8;24;80t");
    Sleep(150);
    return 1;
}

void rc2_win_cursor_restore(void)
{
    (void)vt_write("\033[0 q\033[?25h");
}

/* Do not run curses or serialize game state on the console-handler thread.
 * Ctrl-Break requests an emergency save on the game thread at a safe point.
 * Console close/logoff/shutdown are deliberately not promised: Windows can
 * terminate the process before the game reaches a safe point. */
static BOOL WINAPI console_control(DWORD event)
{
    if (event != CTRL_BREAK_EVENT) return FALSE;
    InterlockedExchange(&emergency_requested, 1);
    return TRUE;
}

static void restore_encoding(void)
{
    if (init_curses) { (void)(endwin)(); init_curses = 0; }
    rc2_win_cursor_restore();
    if (have_output_mode) SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), original_output_mode);
    if (old_in_cp) SetConsoleCP(old_in_cp);
    if (old_out_cp) SetConsoleOutputCP(old_out_cp);
}

void rc2_win_start(int *argc, char ***argv)
{
    int n, i;
    wchar_t **wargv = CommandLineToArgvW(GetCommandLineW(), &n);
    old_in_cp = GetConsoleCP();
    old_out_cp = GetConsoleOutputCP();
    (void) atexit(restore_encoding);
    (void) SetConsoleCP(CP_UTF8);
    (void) SetConsoleOutputCP(CP_UTF8);
    have_output_mode = GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &original_output_mode) != 0;
    direct_launch = detect_direct_launch();
    rc2_win_resize_retry();
    (void)SetConsoleCtrlHandler(console_control, TRUE);
    if (wargv) {
        char **a = calloc((size_t)n + 1, sizeof(*a));
        if (!a) { LocalFree(wargv); rc2_win_write(stderr, JSTR("メモリが足りません。\n", "out of memory\n")); exit(1); }
        for (i = 0; i < n; ++i) {
            a[i] = utf8(wargv[i]);
            if (!a[i]) { LocalFree(wargv); rc2_win_write(stderr, JSTR("コマンドライン引数のUnicode文字が正しくありません。\n", "invalid Unicode argument\n")); exit(1); }
        }
        LocalFree(wargv);
        *argc = n;
        *argv = a;
    }
}

void rc2_win_write(FILE *fp, const char *s)
{
    HANDLE h = GetStdHandle(fp == stderr ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
    DWORD mode, written;
    wchar_t *w;
    fflush(fp);
    if (GetConsoleMode(h, &mode) && (w = wide(s)) != NULL) {
        if (!WriteConsoleW(h, w, (DWORD)wcslen(w), &written, NULL)) fputs(s, fp);
        free(w);
    } else fputs(s, fp);
    fflush(fp);
}

int rc2_win_japanese(void)
{
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_JAPANESE;
}

FILE *rc2_win_fopen(const char *path, const char *mode)
{
    wchar_t *p = wide(path), *m;
    FILE *fp;
    int saved;
    if (!p) return NULL;
    m = wide(mode);
    if (!m) { free(p); return NULL; }
    fp = _wfopen(p, m);
    saved = errno;
    free(p); free(m);
    errno = saved;
    return fp;
}

static HANDLE open_attributes(const char *path)
{
    wchar_t *p = wide(path);
    HANDLE h = INVALID_HANDLE_VALUE;
    if (p) {
        h = CreateFileW(p, FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        free(p);
    }
    return h;
}

static int file_info(const char *path, BY_HANDLE_FILE_INFORMATION *info)
{
    HANDLE h = open_attributes(path);
    int ok;
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = GetFileInformationByHandle(h, info) != 0;
    CloseHandle(h);
    return ok;
}

int md_get_file_id(char *path)
{
    BY_HANDLE_FILE_INFORMATION info;
    uint32_t id;
    if (!file_info(path, &info)) return -1;
    id = info.nFileIndexLow ^ info.nFileIndexHigh ^ info.dwVolumeSerialNumber;
    if (id == UINT32_MAX) id ^= UINT32_C(0x40000000);
    return (int)id;
}

int md_link_count(char *path)
{
    BY_HANDLE_FILE_INFORMATION info;
    if (!file_info(path, &info)) clean_up(JSTR("セーブファイルの情報を取得できません。", "cannot stat saved game"));
    return info.nNumberOfLinks > INT_MAX ? INT_MAX : (int)info.nNumberOfLinks;
}

static void fill_time(struct rogue_time *r, const SYSTEMTIME *t)
{
    r->year = t->wYear - 1900;
    r->month = t->wMonth;
    r->day = t->wDay;
    r->hour = t->wHour;
    r->minute = t->wMinute;
    r->second = t->wSecond;
}

void md_gct(struct rogue_time *r)
{
    SYSTEMTIME t;
    GetLocalTime(&t);
    fill_time(r, &t);
}

void md_gfmt(char *path, struct rogue_time *r)
{
    BY_HANDLE_FILE_INFORMATION info;
    SYSTEMTIME utc, local;
    if (!file_info(path, &info) || !FileTimeToSystemTime(&info.ftLastWriteTime, &utc) ||
        !SystemTimeToTzSpecificLocalTime(NULL, &utc, &local)) clean_up(JSTR("セーブファイルの情報を取得できません。", "cannot stat saved game"));
    fill_time(r, &local);
}

boolean md_df(char *path)
{
    wchar_t *p = wide(path);
    int ok = 0;
    if (p) { ok = DeleteFileW(p) != 0; free(p); }
    return (boolean)ok;
}

char *md_gln(void)
{
    wchar_t name[257];
    DWORD n = sizeof(name) / sizeof(name[0]);
    return GetUserNameW(name, &n) ? utf8(name) : NULL;
}

char *md_getenv(char *name)
{
    wchar_t *key = wide(name), *value;
    DWORD n;
    char *result = NULL;
    if (!key) return NULL;
    n = GetEnvironmentVariableW(key, NULL, 0);
    if (!strcmp(name, "HOME")) {
        /* An MSYS HOME may be /home/... rather than a Win32 path. */
        free(key);
        key = wide("USERPROFILE");
        if (!key) return NULL;
        n = GetEnvironmentVariableW(key, NULL, 0);
    }
    if (n && (value = malloc((size_t)n * sizeof(*value))) != NULL) {
        DWORD actual = GetEnvironmentVariableW(key, value, n);
        if (actual && actual < n) result = utf8(value);
        free(value);
    }
    free(key);
    return result;
}

char *md_malloc(int n) { return malloc((size_t)n); }
int md_gseed(void) { return (int)GetCurrentProcessId(); }
void md_sleep(int seconds) { if (seconds > 0) Sleep((DWORD)seconds * 1000U); }
void md_delay_ms(int ms) { if (ms > 0) Sleep((DWORD)ms); }
_Noreturn void md_exit(int status) { exit(status); }

void md_control_keybord(boolean mode)
{
    /* PDCurses raw mode delivers control characters as input, not signals. */
    if (!mode) { raw(); keypad(stdscr, TRUE); }
}

void md_heed_signals(void) { signals_enabled = 1; }
void md_ignore_signals(void) { signals_enabled = 0; }

void md_slurp(void)
{
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    pending_count = pending_at = 0;
    high_surrogate = up_high = last_down = 0;
    repeats = 0;
    (void)flushinp();
    if (GetConsoleMode(h, &mode)) (void)FlushConsoleInputBuffer(h);
}

/* Direct UTF-16 input for text fields, preserving supplementary scalars.
 * Ordinary commands use PDCursesMod's input queue. */
static int console_scalar(HANDLE h)
{
    INPUT_RECORD record;
    DWORD n;
    for (;;) {
        unsigned int c;
        KEY_EVENT_RECORD *k;
        if (repeats) { --repeats; return repeat_key; }
        DWORD ready = WaitForSingleObject(h, 100);
        if (ready == WAIT_TIMEOUT) { if (idle_command && signals_enabled && !cant_int && InterlockedExchange(&emergency_requested, 0)) error_save(); continue; }
        if (ready != WAIT_OBJECT_0 || !ReadConsoleInputW(h, &record, 1, &n) || n != 1) return EOF;
        if (record.EventType != KEY_EVENT) continue;
        k = &record.Event.KeyEvent;
        c = (unsigned short)k->uChar.UnicodeChar;
        if (!k->bKeyDown) {
            /* Some VT/IME commits deliver non-ASCII only on KeyUp. */
            if (c >= 0xd800 && c <= 0xdbff) { up_high = c; continue; }
            if (c >= 0xdc00 && c <= 0xdfff) {
                if (!up_high) continue;
                c = 0x10000 + ((up_high - 0xd800) << 10) + c - 0xdc00;
                up_high = 0;
            } else if (c < 128) continue;
            if (c == last_down) { last_down = 0; continue; }
            last_down = 0;
            return (int)c;
        }
        if (c >= 0xd800 && c <= 0xdbff) { high_surrogate = c; continue; }
        if (c >= 0xdc00 && c <= 0xdfff) {
            if (!high_surrogate) continue;
            c = 0x10000 + ((high_surrogate - 0xd800) << 10) + c - 0xdc00;
        }
        if (c >= 128) last_down = c;
        else if (c) last_down = 0;
        high_surrogate = 0;
        if (!c) {
            switch (k->wVirtualKeyCode) {
            case VK_RETURN: c = '\n'; break;
            case VK_BACK: c = '\b'; break;
            case VK_ESCAPE: c = 27; break;
            case VK_DELETE: c = 127; break;
            default: continue;
            }
        }
        repeat_key = (int)c;
        repeats = k->wRepeatCount > 1 ? k->wRepeatCount - 1 : 0;
        return (int)c;
    }
}

static int pdc_scalar(int text_input)
{
    wint_t wc;
    for (;;) {
        int rc;
        wtimeout(stdscr, 100);
        rc = wget_wch(stdscr, &wc);
        wtimeout(stdscr, -1);
        if (rc == ERR) {
            if (idle_command && signals_enabled && !cant_int && InterlockedExchange(&emergency_requested, 0)) error_save();
            continue;
        }
        if (rc == OK) {
            unsigned int c = (unsigned int)wc;
            if (c >= 0xd800 && c <= 0xdfff) continue;
            return (int)c;
        }
        switch ((int)wc) {
        case KEY_BACKSPACE: return '\b';
        case KEY_ENTER: return '\n';
        case KEY_DC: if (text_input) return 127; break;
        default: break;
        }
    }
}

int rc2_win_key(int text_input)
{
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    int c;
    if (last_text_mode != text_input) {
        pending_count = pending_at = 0;
        high_surrogate = up_high = last_down = 0;
        repeats = 0;
        last_text_mode = text_input;
    }
    if (pending_at < pending_count) return pending[pending_at++];
    pending_at = pending_count = 0;
    for (;;) {
        c = text_input && GetConsoleMode(h, &mode) ? console_scalar(h) : pdc_scalar(text_input);
        if (c == EOF) return EOF;
        if (c == 3 || c == 28) {
            if (c == 3 && wizard && idle_command && !text_input && signals_enabled && !cant_int) return c;
            if (signals_enabled) { if (c == 3) onintr(); else byebye(); }
            continue;
        }
        if (c < 128) return c;
        if (!text_input) continue;
        if (c < 0x800) {
            pending[0] = 0xc0 | (c >> 6); pending[1] = 0x80 | (c & 63); pending_count = 2;
        } else if (c < 0x10000) {
            pending[0] = 0xe0 | (c >> 12); pending[1] = 0x80 | ((c >> 6) & 63);
            pending[2] = 0x80 | (c & 63); pending_count = 3;
        } else if (c <= 0x10ffff) {
            pending[0] = 0xf0 | (c >> 18); pending[1] = 0x80 | ((c >> 12) & 63);
            pending[2] = 0x80 | ((c >> 6) & 63); pending[3] = 0x80 | (c & 63); pending_count = 4;
        } else continue;
        pending_at = 1;
        return pending[0];
    }
}

int md_read_key(void) { return rc2_win_key(0); }

/* Called between complete turns (not during monster/item mutation).
 * Preserve ordinary queued input; consume only leading key releases and
 * the Ctrl-C event itself. Wizard Ctrl-C remains a command at idle. */
void rc2_win_idle(int enabled)
{
    idle_command = enabled;
    if (enabled && signals_enabled && InterlockedExchange(&emergency_requested, 0)) error_save();
}

void rc2_win_poll(void)
{
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    INPUT_RECORD r;
    DWORD n;
    if (!signals_enabled || cant_int) return;
    if (InterlockedExchange(&emergency_requested, 0)) error_save();
    while (PeekConsoleInputW(h, &r, 1, &n) && n == 1) {
        if (r.EventType != KEY_EVENT) break;
        if (r.Event.KeyEvent.bKeyDown) {
            if (r.Event.KeyEvent.uChar.UnicodeChar != 3 &&
                !(r.Event.KeyEvent.wVirtualKeyCode == 'C' &&
                 (r.Event.KeyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)))) break;
            if (ReadConsoleInputW(h, &r, 1, &n) && n == 1) onintr();
            break;
        }
        if (r.Event.KeyEvent.uChar.UnicodeChar >= 128) break;
        if (!ReadConsoleInputW(h, &r, 1, &n) || n != 1) break;
    }
}

void rc2_win_score_wait(void)
{
    move(0, 0); clrtoeol();
    utf8_draw(0, 0, JSTR(" --スペースで続く-- ", " --press space to continue--"), DCOLS - 1);
    rc2_win_refresh(stdscr);
    wait_for_ack();
}

/* Mask physical cursor movement during curses painting, then restore the
 * terminal profile's cursor shape and visibility. Logical cursor location
 * is left untouched. Supplementary cells are repaired after the paint. */
int rc2_win_refresh(WINDOW *win)
{
    int result, row, col, y, x, rows, cols, saved = 0;
    (void)vt_write("\033[?25l");
    if (GetConsoleOutputCP() && GetConsoleOutputCP() != CP_UTF8) SetConsoleOutputCP(CP_UTF8);
    result = (wrefresh)(win);
    (void)napms(0);
    if (result != ERR && stdscr && win == stdscr) {
        getyx(stdscr, y, x);
        getmaxyx(stdscr, rows, cols);
        if (rows > DROWS) rows = DROWS;
        if (cols > DCOLS) cols = DCOLS;
        for (row = 0; row < rows; ++row) for (col = 0; col < cols - 1; ++col) {
            uint32_t cp = (uint32_t)(mvwinch(stdscr, row, col) & A_CHARTEXT);
            char seq[48], glyph[5];
            if (cp != 0x2694 && (cp <= 0xffff || cp > 0x10ffff)) continue;
            if (cp == 0x2694) { memcpy(glyph, "\xe2\x9a\x94", 4); }
            else {
                glyph[0] = (char)(0xf0 | (cp >> 18)); glyph[1] = (char)(0x80 | ((cp >> 12) & 63));
                glyph[2] = (char)(0x80 | ((cp >> 6) & 63)); glyph[3] = (char)(0x80 | (cp & 63)); glyph[4] = 0;
            }
            if (!saved) { (void)vt_write("\0337"); saved = 1; }
            /* Preserve reverse-video on highlighted score entries. */
            snprintf(seq, sizeof(seq), "\033[%d;%dH%s%s\033[27m", row+1, col+1,
                (mvwinch(stdscr, row, col) & (A_REVERSE | A_STANDOUT)) ? "\033[7m" : "\033[27m", glyph);
            (void)vt_write(seq);
        }
        if (saved) (void)vt_write("\0338");
        move(y, x);
    }
    rc2_win_cursor_restore();
    return result;
}

/* PDC_FORCE_UTF8 handles BMP strings. Preserve supplementary scalars
 * via PDCursesMod's 21-bit chtype rather than 16-bit wchar_t. */
int rc2_win_draw(const char *s)
{
    size_t remaining = strlen(s), n, used = 0;
    char *segment = malloc(remaining + 1);
    uint32_t cp;
    int rc = OK;
    if (!segment) return ERR;
    while (remaining && (n = utf8_decode(s, remaining, &cp)) != 0) {
        if (cp > 0xffff || cp == 0x2694) {
            if (used) {
                segment[used] = 0;
                if (waddstr(stdscr, segment) == ERR) rc = ERR;
                used = 0;
            }
            {
                int before_y, before_x, after_y, after_x;
                getyx(stdscr, before_y, before_x);
                if (waddch(stdscr, (chtype)cp) == ERR) rc = ERR;
                getyx(stdscr, after_y, after_x);
                if (rc2_win_width(cp) == 2 && before_y == after_y && after_x == before_x + 1 &&
                    waddch(stdscr, ' ') == ERR) rc = ERR;
            }
        } else {
            memcpy(segment + used, s, n);
            used += n;
        }
        s += n; remaining -= n;
    }
    if (used) {
        segment[used] = 0;
        if (waddstr(stdscr, segment) == ERR) rc = ERR;
    }
    free(segment);
    return rc;
}
#endif
