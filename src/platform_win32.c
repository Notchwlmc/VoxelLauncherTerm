#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static UINT  g_old_out_cp = 0;
static UINT  g_old_in_cp = 0;
static DWORD g_old_out_mode = 0;
static DWORD g_old_err_mode = 0;
static int   g_out_mode_saved = 0;
static int   g_err_mode_saved = 0;

void win32_init_console(void) {
    g_old_out_cp = GetConsoleOutputCP();
    g_old_in_cp = GetConsoleCP();

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut && hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            g_old_out_mode = mode;
            g_out_mode_saved = 1;
            mode |= ENABLE_PROCESSED_OUTPUT;
            mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, mode);
        }
    }

    HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
    if (hErr && hErr != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hErr, &mode)) {
            g_old_err_mode = mode;
            g_err_mode_saved = 1;
            mode |= ENABLE_PROCESSED_OUTPUT;
            mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hErr, mode);
        }
    }
}

void win32_restore_console(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut && hOut != INVALID_HANDLE_VALUE && g_out_mode_saved) {
        SetConsoleMode(hOut, g_old_out_mode);
    }

    HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
    if (hErr && hErr != INVALID_HANDLE_VALUE && g_err_mode_saved) {
        SetConsoleMode(hErr, g_old_err_mode);
    }

    if (g_old_out_cp) SetConsoleOutputCP(g_old_out_cp);
    if (g_old_in_cp) SetConsoleCP(g_old_in_cp);
}

static wchar_t *utf8_to_wide(const char *s) {
    if (!s) return NULL;
    int len = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (len <= 0) return NULL;
    wchar_t *w = (wchar_t *)malloc((size_t)len * sizeof(wchar_t));
    if (!w) return NULL;
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, w, len)) {
        free(w);
        return NULL;
    }
    return w;
}

static void append_wide_arg(wchar_t *out, size_t out_cap, size_t *pos, const wchar_t *arg, int first) {
    size_t len = wcslen(arg);
    int need_quote = (len == 0);
    for (size_t i = 0; i < len; i++) {
        if (arg[i] == L' ' || arg[i] == L'\t' || arg[i] == L'"') {
            need_quote = 1;
            break;
        }
    }

    if (!first) {
        if (*pos + 1 < out_cap) out[*pos] = L' ';
        (*pos)++;
    }

    if (need_quote) {
        if (*pos + 1 < out_cap) out[(*pos)++] = L'"';
        for (size_t i = 0; i < len; i++) {
            if (arg[i] == L'"') {
                if (*pos + 2 < out_cap) {
                    out[(*pos)++] = L'\\';
                    out[(*pos)++] = L'"';
                }
            } else {
                if (*pos + 1 < out_cap) out[(*pos)++] = arg[i];
            }
        }
        if (*pos + 1 < out_cap) out[(*pos)++] = L'"';
    } else {
        for (size_t i = 0; i < len; i++) {
            if (*pos + 1 < out_cap) out[(*pos)++] = arg[i];
        }
    }

    if (*pos < out_cap) out[*pos] = L'\0';
}

static void argv_to_cmdline_w(char *const argv[], wchar_t *out, size_t out_cap) {
    out[0] = L'\0';
    size_t pos = 0;
    for (int i = 0; argv[i]; i++) {
        wchar_t *warg = utf8_to_wide(argv[i]);
        if (!warg) warg = _wcsdup(L"");
        if (!warg) break;
        append_wide_arg(out, out_cap, &pos, warg, i == 0);
        free(warg);
    }
}

int win32_spawn_ex(char *const argv[], const char *work_dir,
                   const char *log_path, int wait_exit, int priority,
                   unsigned long *out_pid, int *exit_code) {
    wchar_t cmdline[32768];
    argv_to_cmdline_w(argv, cmdline, sizeof(cmdline) / sizeof(cmdline[0]));

    wchar_t *wwork_dir = work_dir ? utf8_to_wide(work_dir) : NULL;
    wchar_t *wlog_path = log_path ? utf8_to_wide(log_path) : NULL;
    if (log_path && !wlog_path) {
        free(wwork_dir);
        return -1;
    }

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    HANDLE hLog = INVALID_HANDLE_VALUE;
    HANDLE hNul = INVALID_HANDLE_VALUE;
    DWORD flags = 0;

    if (wlog_path) {
        hLog = CreateFileW(wlog_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hLog == INVALID_HANDLE_VALUE) {
            free(wwork_dir);
            free(wlog_path);
            return -1;
        }

        hNul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdInput  = hNul;
        si.hStdOutput = hLog;
        si.hStdError  = hLog;
        flags |= CREATE_NO_WINDOW;
    }

    BOOL ok = CreateProcessW(NULL, cmdline, NULL, NULL,
                             wlog_path ? TRUE : FALSE,
                             flags, NULL, wwork_dir, &si, &pi);
    if (hLog != INVALID_HANDLE_VALUE) CloseHandle(hLog);
    if (hNul != INVALID_HANDLE_VALUE) CloseHandle(hNul);
    free(wwork_dir);
    free(wlog_path);
    if (!ok) return -1;

    DWORD prio = NORMAL_PRIORITY_CLASS;
    switch (priority) {
    case 0: prio = IDLE_PRIORITY_CLASS; break;
    case 1: prio = BELOW_NORMAL_PRIORITY_CLASS; break;
    case 2: prio = NORMAL_PRIORITY_CLASS; break;
    case 3: prio = ABOVE_NORMAL_PRIORITY_CLASS; break;
    case 4: prio = HIGH_PRIORITY_CLASS; break;
    }
    SetPriorityClass(pi.hProcess, prio);

    if (out_pid) *out_pid = (unsigned long)pi.dwProcessId;

    if (wait_exit) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = 0;
        GetExitCodeProcess(pi.hProcess, &code);
        if (exit_code) *exit_code = (int)code;
    } else {
        if (exit_code) *exit_code = 0;
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return 0;
}

int win32_spawn(char *const argv[], const char *work_dir, int *exit_code) {
    unsigned long pid = 0;
    return win32_spawn_ex(argv, work_dir, NULL, 1, 2, &pid, exit_code);
}

typedef struct {
    DWORD pid;
    HWND  hwnd;
} FindWinData;

static BOOL CALLBACK enum_find_window_proc(HWND hwnd, LPARAM lParam) {
    FindWinData *data = (FindWinData *)lParam;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != data->pid) return TRUE;
    if (!IsWindowVisible(hwnd)) return TRUE;

    wchar_t cls[128] = {0};
    GetClassNameW(hwnd, cls, 128);
    if (wcsstr(cls, L"SDL_app") || wcsstr(cls, L"GLFW") || wcsstr(cls, L"LWJGL")) {
        data->hwnd = hwnd;
        return FALSE;
    }

    wchar_t title[256] = {0};
    GetWindowTextW(hwnd, title, 256);
    if (wcsstr(title, L"Minecraft")) {
        data->hwnd = hwnd;
        return FALSE;
    }
    return TRUE;
}

typedef struct {
    DWORD pid;
    char  title[160];
    int   set_title;
} WindowOpts;

static DWORD WINAPI window_fix_thread(LPVOID arg) {
    WindowOpts *opts = (WindowOpts *)arg;
    HWND hwnd = NULL;

    for (int i = 0; i < 300; i++) {
        FindWinData data;
        data.pid = opts->pid;
        data.hwnd = NULL;
        EnumWindows(enum_find_window_proc, (LPARAM)&data);
        if (data.hwnd) { hwnd = data.hwnd; break; }
        Sleep(100);
    }

    if (hwnd && opts->set_title) {
        Sleep(800);
        wchar_t *wt = utf8_to_wide(opts->title);
        if (wt) {
            SetWindowTextW(hwnd, wt);
            free(wt);
        }
    }

    free(opts);
    return 0;
}

void win32_apply_window_opts(unsigned long pid,
                             const char *title, int set_title,
                             int width, int height,
                             int fullscreen, int set_size) {
    (void)width;
    (void)height;
    (void)fullscreen;
    (void)set_size;

    WindowOpts *opts = (WindowOpts *)calloc(1, sizeof(WindowOpts));
    if (!opts) return;
    opts->pid = (DWORD)pid;
    if (title) snprintf(opts->title, sizeof(opts->title), "%s", title);
    opts->set_title = set_title;
    HANDLE th = CreateThread(NULL, 0, window_fix_thread, opts, 0, NULL);
    if (th) CloseHandle(th);
}
#endif