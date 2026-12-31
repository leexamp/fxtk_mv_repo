/* eh_mw.c — Electric Hornet (Ajajah!!!) 小蜜蜂跳舞 6 原生多窗口实时 MV
 * Zero-overlap multi-screen layout (never buries a window's text).
 * Modes per window:
 *   STAGE: AI happywan bee dance video (progressively loaded JPEG frames) + vector articulated dancing bee for intro/breakdown/countdown.
 *   MEL:   Melody piano-roll with real extracted notes & lighting keys.
 *   HIVE:  Hexagon honeycomb spectrum energy grid.
 *   CAM2:  Second AI bee camera angle OR beat-synced AI pose-swap dance.
 *   CHAP:  4-3-2-1 beat countdown & drop-impact placards (only when needed, others stay visible).
 *   LYRIC: 192 BPM beat dots + section + spectrum energy bar (no fabricated lyrics).
 * Audio: pre-baked 48kHz 16-bit PCM audio.wav (Win32 native MCI / Linux ffplay). Default silent; --sound enables audio.
 * Exit group: right-click any window / Esc / Q / Ctrl+C / close terminal.
 */
#define _POSIX_C_SOURCE 200809L
#include "draw_base.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "placards.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#include "vendor/stb/stb_image.h"

#include "fxtk_win.h"
#include "fxtk_mw.h"

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <wchar.h>
#else
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#define C_BLACK FX_RGB(0, 0, 0)
#define C_BEE_Y FX_RGB(255, 206, 26)
#define C_BEE_HL FX_RGB(255, 236, 120)
#define C_BEE_D FX_RGB(216, 150, 10)
#define C_INK FX_RGB(26, 24, 24)
#define C_EC FX_RGB(45, 245, 255)
#define C_MG FX_RGB(255, 63, 164)
#define C_VL FX_RGB(146, 92, 255)
#define C_WING FX_RGB(202, 238, 252)
#define C_WING_B FX_RGB(116, 192, 232)
#define C_BLUSH FX_RGB(255, 122, 88)
#define C_IRIS FX_RGB(110, 58, 18)

#define NW 6
enum { W_STAGE = 0, W_MEL = 1, W_HIVE = 2, W_CAM = 3, W_CHAP = 4, W_BAR = 5 };
static const int WIN_W[NW] = { 1152, 576, 432, 576, 760, 1280 };
static const int WIN_H[NW] = { 648, 360, 270, 360, 420, 124 };
static const char *WIN_TITLE[NW] = {
    "Electric Hornet // BEE STAGE", "Melody // PIANO ROLL", "Hive // HEX ENERGY",
    "Bee Cam 2 // DANCE", "Electric Drop // SIGNAL", "Beat Bar // 192 BPM",
};

static int s_win_id[NW] = { -1, -1, -1, -1, -1, -1 };
static fx_widget_t *s_roots[NW] = { NULL };
static int s_prev_x[NW], s_prev_y[NW], s_prev_vis[NW];
static int s_last_ord[NW] = { -1, -1, -1, -1, -1, -1 };
static int s_z_dirty = 1, s_vis_gen = 0;
static volatile int s_stop_flag = 0;
static double s_t_cur = 0.0;
static int s_want_audio = 0, s_paused = 0;

typedef struct { float x, y; int vis, sub; } WinPos;

static void on_stop_sig(int sig) { (void)sig; s_stop_flag = 1; }
#ifdef _WIN32
static BOOL WINAPI on_ctrl_handler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_CLOSE_EVENT || type == CTRL_BREAK_EVENT) { s_stop_flag = 1; return TRUE; }
    return FALSE;
}
static BOOL CALLBACK enum_strip_topmost(HWND hwnd, LPARAM lp) {
    (void)lp;
    DWORD pid = 0; GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    char cls[64] = { 0 }; GetClassNameA(hwnd, cls, 63);
    if (strcmp(cls, "fxtk_mw") != 0) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex & WS_EX_TOPMOST) {
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex & ~(LONG_PTR)WS_EX_TOPMOST);
        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    return TRUE;
}
static void strip_topmost_all(void) { EnumWindows(enum_strip_topmost, 0); }
static int enum_cnt_top(HWND hwnd, LPARAM lp) {
    DWORD pid = 0; GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    char cls[64] = { 0 }; GetClassNameA(hwnd, cls, 63);
    if (strcmp(cls, "fxtk_mw") == 0 && (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST)) (*(int *)lp)++;
    return TRUE;
}
static int count_topmost(void) { int n = 0; EnumWindows(enum_cnt_top, (LPARAM)&n); return n; }
#endif

static void get_exe_dir(char *buf, int cap) {
    buf[0] = 0;
#ifdef _WIN32
    GetModuleFileNameA(NULL, buf, cap - 1);
    char *p = strrchr(buf, '\\'); if (!p) p = strrchr(buf, '/');
    if (p) *p = 0;
#else
    ssize_t n = readlink("/proc/self/exe", buf, cap - 1);
    if (n > 0) { buf[n] = 0; char *p = strrchr(buf, '/'); if (p) *p = 0; }
#endif
}

/* Resolve a relative asset file to an existing path (project cwd, exe dir flat, or exe dir + rel). */
static int resolve_file(const char *rel, const char *flat_name, char *out, size_t cap) {
    char exe_dir[1024], cand[1400];
    FILE *fp = fopen(rel, "rb");
    if (fp) { fclose(fp); snprintf(out, cap, "%s", rel); return 1; }
    get_exe_dir(exe_dir, sizeof exe_dir);
    snprintf(cand, sizeof cand, "%s/%s", exe_dir, flat_name);
    fp = fopen(cand, "rb"); if (fp) { fclose(fp); snprintf(out, cap, "%s", cand); return 1; }
    snprintf(cand, sizeof cand, "%s/%s", exe_dir, rel);
    fp = fopen(cand, "rb"); if (fp) { fclose(fp); snprintf(out, cap, "%s", cand); return 1; }
    return 0;
}

/* ================= AI clips (JPEG sequence frames, progressive non-blocking load) ================= */
#define MAX_CLIPS 8
#define MAX_FRAMES 200
typedef struct {
    int discovered, done, next_i, frames, w, h;
    char dir[600];
    fx_image_t *img[MAX_FRAMES];
} ClipSeq;
static ClipSeq s_clips[MAX_CLIPS];
static int s_avail[MAX_CLIPS], s_avail_n = 0;
static int s_discover_done = 0;
static float s_discover_timer = 0.0f;

static void scan_clips_once(void) {
    for (int i = 0; i < MAX_CLIPS; i++) {
        if (s_clips[i].discovered) continue;
        char rel[128], p1[1400], path[1600];
        snprintf(rel, sizeof rel, "assets/clips/c%d/f_0001.jpg", i);
        char flat[64]; snprintf(flat, sizeof flat, "f_0001.jpg");
        if (resolve_file(rel, flat, p1, sizeof p1)) {
            snprintf(path, sizeof path, "%s", p1);
            char *slash = strrchr(path, '/'); if (slash) *slash = 0;
            snprintf(s_clips[i].dir, sizeof s_clips[i].dir, "%s", path);
            s_clips[i].discovered = 1; s_clips[i].done = 0; s_clips[i].next_i = 0; s_clips[i].frames = 0;
            fprintf(stderr, "[clips] discovered c%d dir=%s\n", i, s_clips[i].dir);
        } else {
            /* fallback flat layout: <exe>/c<i>/f_0001.jpg */
            char ed[1024]; get_exe_dir(ed, sizeof ed);
            snprintf(path, sizeof path, "%s/c%d/f_0001.jpg", ed, i);
            FILE *fp = fopen(path, "rb");
            if (fp) {
                fclose(fp);
                char *sl = strrchr(path, '/'); if (sl) *sl = 0;
                snprintf(s_clips[i].dir, sizeof s_clips[i].dir, "%s", path);
                s_clips[i].discovered = 1; s_clips[i].done = 0; s_clips[i].next_i = 0; s_clips[i].frames = 0;
                fprintf(stderr, "[clips] discovered flat c%d dir=%s\n", i, s_clips[i].dir);
            }
        }
    }
    /* update available list (clips with at least 12 decoded frames) */
    s_avail_n = 0;
    for (int i = 0; i < MAX_CLIPS; i++) {
        if (s_clips[i].discovered && s_clips[i].frames >= 12) s_avail[s_avail_n++] = i;
    }
}

static void load_clips_step(int budget) {
    for (int i = 0; i < MAX_CLIPS && budget > 0; i++) {
        ClipSeq *c = &s_clips[i];
        if (!c->discovered || c->done) continue;
        while (budget > 0 && !c->done) {
            int idx = c->next_i + 1; /* 1-based filenames */
            char path[1400];
            snprintf(path, sizeof path, "%s/f_%04d.jpg", c->dir, idx);
            int w = 0, h = 0, comp = 0;
            unsigned char *px = stbi_load(path, &w, &h, &comp, 3);
            if (!px) {
                c->done = 1;
                fprintf(stderr, "[clips] c%d ready: %d frames (%dx%d)\n", i, c->frames, c->w, c->h);
                break;
            }
            if (c->next_i < MAX_FRAMES) {
                fx_image_t *im = fx_image_create(w, h);
                if (im) {
                    for (int p = 0; p < w * h; p++) im->px[p] = FX_RGB(px[p * 3], px[p * 3 + 1], px[p * 3 + 2]);
                    c->img[c->next_i] = im;
                    c->w = w; c->h = h;
                    c->next_i++; c->frames = c->next_i;
                    budget--;
                }
                stbi_image_free(px);
                if (!im) { c->done = 1; break; }
            } else {
                stbi_image_free(px);
                c->done = 1;
            }
        }
    }
    s_avail_n = 0;
    for (int i = 0; i < MAX_CLIPS; i++) if (s_clips[i].discovered && s_clips[i].frames >= 12) s_avail[s_avail_n++] = i;
}

static void draw_clip_frame(int slot, int clip_idx, float vt) {
    /* draws clip frame covering full current virtual canvas */
    int cidx = s_avail[clip_idx % s_avail_n];
    ClipSeq *c = &s_clips[cidx];
    if (c->frames < 2) return;
    int f = ((int)floorf(vt * 24.0f)) % c->frames; if (f < 0) f += c->frames;
    fx_image_t *im = c->img[f];
    if (!im) return;
    fx_draw_image(im, (int)floorf(0 * s_kx), (int)floorf(0 * s_ky), (int)ceilf(s_cw), (int)ceilf(s_ch));
    (void)slot;
}

static fx_image_t *s_poses[4];
static void load_poses(void) {
    for (int i = 0; i < 4; i++) {
        char rel[80], path[1400];
        snprintf(rel, sizeof rel, "assets/poses/pose_%d.jpg", i);
        if (!resolve_file(rel, rel, path, sizeof path)) {
            char ed[1024]; get_exe_dir(ed, sizeof ed);
            snprintf(path, sizeof path, "%s/pose_%d.jpg", ed, i);
        }
        int w = 0, h = 0, c = 0;
        unsigned char *px = stbi_load(path, &w, &h, &c, 3);
        if (!px) continue;
        s_poses[i] = fx_image_create(w, h);
        if (s_poses[i]) for (int p = 0; p < w * h; p++) s_poses[i]->px[p] = FX_RGB(px[p * 3], px[p * 3 + 1], px[p * 3 + 2]);
        stbi_image_free(px);
    }
}
static void draw_pose_sprite(int idx, float cx, float cy, float sz, float rot_scale_x, float rot_scale_y) {
    idx = ((idx % 4) + 4) % 4;
    if (!s_poses[idx]) return;
    float dw = sz * rot_scale_x, dh = sz * rot_scale_y;
    fx_draw_image(s_poses[idx], (int)lroundf((cx - dw * 0.5f) * s_kx), (int)lroundf((cy - dh * 0.5f) * s_ky), (int)lroundf(dw * s_kx), (int)lroundf(dh * s_ky));
}

/* ================= Audio (audio.wav) ================= */
#ifndef _WIN32
static pid_t audio_pid = -1;
static char s_audio_path[1200] = "assets/audio/audio.wav";
static void start_ffplay_at(double t) {
    if (audio_pid > 0) { kill(audio_pid, SIGKILL); waitpid(audio_pid, NULL, 0); audio_pid = -1; }
    if (t < 0) t = 0;
    char ts[32]; snprintf(ts, sizeof ts, "%.3f", t);
    audio_pid = fork();
    if (audio_pid == 0) {
        setenv("SDL_AUDIODRIVER", "pulseaudio", 1);
        setenv("PULSE_LATENCY_MSEC", "60", 1);
        execlp("ffplay", "ffplay", "-nodisp", "-autoexit", "-loglevel", "error", "-ss", ts, s_audio_path, (char *)NULL);
        _exit(127);
    }
}
static void stop_audio(void) { if (audio_pid > 0) { kill(audio_pid, SIGKILL); waitpid(audio_pid, NULL, 0); audio_pid = -1; } }
static void audio_play_or_restart(double t) { start_ffplay_at(t); }
static void audio_set_pause(int p) { if (audio_pid > 0) kill(audio_pid, p ? SIGSTOP : SIGCONT); }
#else
static void mci_exec(const wchar_t *cmd) { mciSendStringW(cmd, NULL, 0, NULL); }
static void mci_play_at(double sec) { wchar_t cmd[128]; int ms = (int)(sec < 0 ? 0 : sec * 1000.0); swprintf(cmd, 128, L"play eh_au from %d", ms); mci_exec(cmd); }
static void stop_audio(void) { mci_exec(L"stop eh_au"); mci_exec(L"close eh_au"); }
static void audio_play_or_restart(double t) { mci_play_at(t); }
static void audio_set_pause(int p) { if (p) mci_exec(L"pause eh_au"); else { mci_exec(L"resume eh_au"); mci_play_at(s_t_cur); } }
static double audio_pos_sec(void) {
    wchar_t buf[64] = L"0"; mciSendStringW(L"status eh_au position", buf, 63, NULL);
    return (double)wcstol(buf, NULL, 10) / 1000.0;
}
static int init_win_audio(void) {
    char ap[1200]; wchar_t wp[1300], cmd[1400];
    if (!resolve_file("assets/audio/audio.wav", "audio.wav", ap, sizeof ap)) return 0;
    MultiByteToWideChar(CP_UTF8, 0, ap, -1, wp, 1300);
    mci_exec(L"close eh_au");
    swprintf(cmd, 1400, L"open \"%ls\" type waveaudio alias eh_au", wp);
    if (mciSendStringW(cmd, NULL, 0, NULL) != 0) { fprintf(stderr, "[audio-win] MCI open failed\n"); return 0; }
    mci_exec(L"set eh_au time format ms");
    fprintf(stderr, "[audio-win] MCI waveaudio opened OK\n");
    return 1;
}
#endif

/* ================= Section map (192 BPM) ================= */
static int section_id(float t) {
    if (t < 10.699f) return 0;      /* intro */
    if (t < 32.0f) return 1;        /* groove 1 */
    if (t < 58.2f) return 2;        /* groove 2 */
    if (t < 72.0f) return 3;        /* build wave */
    if (t < 86.011f) return 4;      /* funny quiet breakdown */
    if (t < 91.011f) return 5;      /* 4-bar countdown riser */
    if (t < 112.0f) return 6;       /* MEGA DROP */
    if (t < 117.574f) return 7;     /* short breath */
    if (t < 131.0f) return 8;       /* final wave */
    return 9;                        /* outro coda */
}
static const char *sec_cn(int sec) {
    static const char *S[10] = { "前奏 · 小蜜蜂登场", "第一舞曲 · 扭起来", "群蜂乱舞 · 摇摆", "电音升温 · 蓄力", "音乐停了？ · 小蜜蜂懵了", "全场屏息 · 倒计时", "主 DROP · 小蜜蜂狂欢", "喘口气 · 抖腿准备", "最后一波 · 蜂群热舞", "谢幕 · 小蜜蜂下班" };
    return S[sec % 10];
}

static void compute_winpos(float t, WinPos wp[NW]) {
    int sec = section_id(t);
    /* Zero-overlap constellation slots on 1920x1080 (LYRIC dock bottom y>=950) */
    float kx = kick_pulse(t);
    wp[W_STAGE].vis = 1;
    wp[W_STAGE].x = 16.0f; wp[W_STAGE].y = 12.0f - kx * 2.0f;
    wp[W_STAGE].sub = 0;

    wp[W_MEL].vis = (sec != 9) ? 1 : 0;
    wp[W_MEL].x = 1192.0f; wp[W_MEL].y = 12.0f - kx * 3.0f;

    /* Right-mid slot: HIVE or CAM alternate? Keep dedicated windows at fixed slots so content never jumps between window bodies */
    wp[W_CAM].vis = (sec != 9 && t > 2.0f) ? 1 : 0;
    wp[W_CAM].x = 1192.0f; wp[W_CAM].y = 388.0f;

    wp[W_HIVE].vis = (sec != 9 && t > 3.2f) ? 1 : 0;
    wp[W_HIVE].x = 16.0f; wp[W_HIVE].y = 674.0f - kx * 2.0f;

    /* CHAP modal: only in center gap or replacing right-mid CAM briefly (hide CAM when CHAP visible so CHAP is never blocked) */
    wp[W_CHAP].vis = 0; wp[W_CHAP].sub = 0; wp[W_CHAP].x = 580; wp[W_CHAP].y = 240;
    if (sec == 5) {
        /* 4-3-2-1 countdown occupies right-center, sits above STAGE & HIVE boundary without covering CHAP itself */
        wp[W_CHAP].vis = 1; wp[W_CHAP].sub = 1;
        wp[W_CHAP].x = 1040.0f; wp[W_CHAP].y = 120.0f;
        wp[W_MEL].vis = 0; wp[W_CAM].vis = 0; /* clear space around countdown modal */
        wp[W_STAGE].x = 16.0f; wp[W_STAGE].y = 12.0f;
    } else if (sec == 6 && t < 92.9f) {
        wp[W_CHAP].vis = 1; wp[W_CHAP].sub = 2;
        wp[W_CHAP].x = 1040.0f; wp[W_CHAP].y = 120.0f;
        wp[W_MEL].vis = 0; wp[W_CAM].vis = 0;
    } else if (t >= 10.699f && t < 12.0f) {
        wp[W_CHAP].vis = 1; wp[W_CHAP].sub = 3; /* first drop bee warning */
        wp[W_CHAP].x = 1040.0f; wp[W_CHAP].y = 120.0f;
        wp[W_MEL].vis = 0; wp[W_CAM].vis = 0;
    } else if (t >= 117.574f && t < 118.8f) {
        wp[W_CHAP].vis = 1; wp[W_CHAP].sub = 3;
        wp[W_CHAP].x = 1040.0f; wp[W_CHAP].y = 120.0f;
        wp[W_MEL].vis = 0; wp[W_CAM].vis = 0;
    }
    /* Keep CHAP above bottom-left HIVE: CHAP width 760 at x=1040 -> x 1040..1800, y 120..540, MEL/CAM hidden then, HIVE at x 16..448 y 674+ no overlap, STAGE drawn underneath rank lower */
    wp[W_BAR].vis = 1; wp[W_BAR].x = 320.0f; wp[W_BAR].y = 950.0f; wp[W_BAR].sub = 0;
}

static void apply_win_states(float t, WinPos wp[NW]) {
    (void)t;
    for (int i = 0; i < NW; i++) {
        if (s_win_id[i] < 0) continue;
        if (wp[i].vis != s_prev_vis[i]) {
            fxtk_win_show(s_win_id[i], wp[i].vis);
            s_z_dirty = 1; s_vis_gen++;
            s_prev_vis[i] = wp[i].vis;
            if (wp[i].vis) s_prev_x[i] = -99999;
        }
    }
    for (int i = 0; i < NW; i++) {
        if (!wp[i].vis) continue;
        int x = (int)lroundf(wp[i].x), y = (int)lroundf(wp[i].y);
        if (x != s_prev_x[i] || y != s_prev_y[i]) { fxtk_win_move(s_win_id[i], x, y); s_prev_x[i] = x; s_prev_y[i] = y; }
    }
    int ord2[NW] = { 0, 1, 2, 3, 4, 5 };
    int rank[NW];
    rank[W_STAGE] = 10; rank[W_HIVE] = 20; rank[W_MEL] = 24; rank[W_CAM] = 28;
    rank[W_BAR] = 44; rank[W_CHAP] = 56;
    for (int a = 0; a < NW; a++) for (int b = a + 1; b < NW; b++) {
        if (rank[ord2[b]] < rank[ord2[a]]) { int tmp = ord2[a]; ord2[a] = ord2[b]; ord2[b] = tmp; }
    }
    int changed = (s_last_ord[0] == -1);
    for (int i = 0; i < NW && !changed; i++) if (ord2[i] != s_last_ord[i]) changed = 1;
    static int last_vis_gen = -1;
    if (changed || s_z_dirty || last_vis_gen != s_vis_gen) {
        for (int i = 0; i < NW; i++) { int id = ord2[i]; if (wp[id].vis) fxtk_win_raise(s_win_id[id]); }
        for (int i = 0; i < NW; i++) s_last_ord[i] = ord2[i];
        s_z_dirty = 0; last_vis_gen = s_vis_gen;
    }
}

/* ================= Primitives (polygon ellipse & hazard stripe) ================= */
static void ellip_poly(float cx, float cy, float rx, float ry, float rot, uint32_t col, int segs) {
    float cr = cosf(rot), sr = sinf(rot);
    float px0 = cx + cr * rx, py0 = cy + sr * rx;
    for (int i = 1; i < segs; i++) {
        float a0 = (float)i / segs * 6.2831853f;
        float x0 = cosf(a0) * rx, y0 = sinf(a0) * ry;
        float x1 = cosf(a0 - 6.2831853f / segs) * rx, y1 = sinf(a0 - 6.2831853f / segs) * ry;
        float ax = cx + x1 * cr - y1 * sr, ay = cy + x1 * sr + y1 * cr;
        float bx = cx + x0 * cr - y0 * sr, by = cy + x0 * sr + y0 * cr;
        triw(px0, py0, ax, ay, bx, by, col);
    }
}
static void ellip_ring(float cx, float cy, float rx, float ry, float rot, float th, uint32_t col, int segs) {
    float cr = cosf(rot), sr = sinf(rot);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i / segs * 6.2831853f, a1 = (float)(i + 1) / segs * 6.2831853f;
        float x0 = cosf(a0) * rx, y0 = sinf(a0) * ry, x1 = cosf(a1) * rx, y1 = sinf(a1) * ry;
        float ax = cx + x0 * cr - y0 * sr, ay = cy + x0 * sr + y0 * cr;
        float bx = cx + x1 * cr - y1 * sr, by = cy + x1 * sr + y1 * cr;
        float nx0 = cosf(a0) * (rx - th), ny0 = sinf(a0) * (ry - th);
        float nx1 = cosf(a1) * (rx - th), ny1 = sinf(a1) * (ry - th);
        float ix0 = cx + nx0 * cr - ny0 * sr, iy0 = cy + nx0 * sr + ny0 * cr;
        float ix1 = cx + nx1 * cr - ny1 * sr, iy1 = cy + nx1 * sr + ny1 * cr;
        quadw(ix0, iy0, ax, ay, bx, by, ix1, iy1, col);
    }
}
static void hazard_strip(float x, float y, float w, float h) {
    int n = (int)(w / 24.0f);
    for (int i = 0; i < n; i++) {
        uint32_t c = (i % 2 == 0) ? C_BEE_Y : C_INK;
        float x0 = x + i * 24.0f;
        quadw(x0, y, x0 + 24.0f, y, x0 + 16.0f, y + h, x0 - 8.0f, y + h, c);
    }
}

/* ================= Articulated vector dancing bee ================= */
static float b_ox, b_oy, b_rot, b_sc;
static void b_set_xf(float ox, float oy, float rot, float sc) { b_ox = ox; b_oy = oy; b_rot = rot; b_sc = sc; }
static void b_pt(float lx, float ly, float *ox, float *oy) {
    float cr = cosf(b_rot), sr = sinf(b_rot);
    *ox = b_ox + (lx * cr - ly * sr) * b_sc;
    *oy = b_oy + (lx * sr + ly * cr) * b_sc;
}
static void b_ellip(float lx, float ly, float rx, float ry, float lrot, uint32_t col) {
    float x, y; b_pt(lx, ly, &x, &y);
    ellip_poly(x, y, rx * b_sc, ry * b_sc, lrot + b_rot, col, 24);
}
static void b_ellip_o(float lx, float ly, float rx, float ry, float lrot, uint32_t col, uint32_t outl, float ow) {
    b_ellip(lx, ly, rx + ow, ry + ow, lrot, outl);
    b_ellip(lx, ly, rx, ry, lrot, col);
}
static void b_line(float x1, float y1, float x2, float y2, float th, uint32_t col) {
    float ax, ay, bx, by; b_pt(x1, y1, &ax, &ay); b_pt(x2, y2, &bx, &by);
    linew(ax, ay, bx, by, th * b_sc, col);
}
static void b_circ(float lx, float ly, float r, uint32_t col) { b_ellip(lx, ly, r, r, 0, col); }
static void b_circ_o(float lx, float ly, float r, uint32_t col, uint32_t outl, float ow) { b_circ(lx, ly, r + ow, outl); b_circ(lx, ly, r, col); }
static void b_tri(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t col) {
    float a, b, c, d, e, f; b_pt(x1, y1, &a, &b); b_pt(x2, y2, &c, &d); b_pt(x3, y3, &e, &f);
    triw(a, b, c, d, e, f, col);
}

/* move: 0 groove bounce, 1 arms wave, 2 hip twist kick, 3 disco point, 4 party jump, 5 spin crazy, 6 confused idle, 7 crouch tremble, 8 bow */
static void draw_bee(float cx, float cy, float scale, float t, int move, float seed) {
    float beat_ph = ((t - BEAT_ORIGIN) / BEAT_SEC); beat_ph -= floorf(beat_ph);
    float hop = (move == 6) ? 4.0f : (move == 7 ? 2.0f : fabsf(sinf(beat_ph * 3.14159f)) * 36.0f);
    float sway = (move == 6) ? 0.04f : (move == 2 ? 0.24f : 0.14f);
    float rot = sinf(t * 6.2831853f / BEAT_SEC * 0.5f + seed) * sway;
    float tx = cx, ty = cy;
    if (move == 7) { tx += sinf(t * 63.0f + seed) * 7.0f; ty += cosf(t * 51.0f) * 5.0f; }
    if (move == 2) tx += sinf(t * 6.0f) * 28.0f;
    if (move == 5) rot = sinf(t * 12.0f + seed) * 0.6f;
    if (move == 8) rot = 0.28f * clamp01(sinf(t * 2.0f) * 0.5f + 0.6f);
    ty -= hop;

    b_set_xf(tx, ty, rot, scale);
    float mid_e = env_val(ENV_MID, t);

    /* 1. Wings (flapping fast) */
    float wf = (move >= 4 || move == 5) ? 68.0f : 42.0f;
    float flap = sinf(t * wf + seed) * 0.52f;
    b_ellip(-118, -12, 64, 32, -0.55f - flap * 0.6f, mixc(C_WING, C_WING_B, 0.25f));
    b_ellip(118, -12, 64, 32, 0.55f + flap * 0.6f, mixc(C_WING, C_WING_B, 0.25f));
    b_ellip_o(-95, 38, 52, 26, 0.25f - flap * 0.7f, C_WING, C_WING_B, 3);
    b_ellip_o(95, 38, 52, 26, -0.25f + flap * 0.7f, C_WING, C_WING_B, 3);
    b_ellip(-100, 34, 44, 21, 0.25f - flap * 0.7f, C_WING);
    b_ellip(100, 34, 44, 21, -0.25f + flap * 0.7f, C_WING);
    /* main front wings */
    b_ellip_o(-104, -18, 58, 30, -0.55f - flap * 0.6f, C_WING, C_WING_B, 3.5f);
    b_ellip_o(104, -18, 58, 30, 0.55f + flap * 0.6f, C_WING, C_WING_B, 3.5f);

    /* 2. Legs */
    float la = sinf(t * 9.0f + seed) * 0.7f, lb = -la;
    if (move == 4) { la = -0.7f; lb = 0.7f; }
    if (move == 6 || move == 8) { la = 0.08f; lb = -0.08f; }
    float lfx = -38.0f + sinf(la) * 62.0f, lfy = 150.0f + cosf(la) * 58.0f - 30.0f;
    float rfx = 38.0f + sinf(lb) * 62.0f, rfy = 150.0f + cosf(lb) * 58.0f - 30.0f;
    b_line(-36, 125, lfx, lfy, 13, C_INK); b_line(36, 125, rfx, rfy, 13, C_INK);
    b_ellip(lfx - 6, lfy + 8, 24, 15, -0.3f, C_INK);
    b_ellip(rfx + 6, rfy + 8, 24, 15, 0.3f, C_INK);

    /* 3. Striped oval body via rotated horizontal chord quads */
    float brx = 84.0f, bry = 95.0f, bcy = 58.0f;
    const int ROWS = 22;
    for (int r = 0; r < ROWS; r++) {
        float y0 = bcy - bry + (2.0f * bry) * r / ROWS;
        float y1 = bcy - bry + (2.0f * bry) * (r + 1) / ROWS;
        float ym = (y0 + y1) * 0.5f;
        float u0 = (y0 - bcy) / bry, u1 = (y1 - bcy) / bry;
        float h0 = brx * sqrtf(fmaxf(0.0f, 1.0f - u0 * u0));
        float h1 = brx * sqrtf(fmaxf(0.0f, 1.0f - u1 * u1));
        float v = fmodf(ym + 200.0f, 62.0f);
        uint32_t c = (v < 26.0f && ym > -52.0f) ? C_INK : C_BEE_Y;
        float ax, ay, bx, by, dx, dy, ex, fy;
        b_pt(-h0, y0, &ax, &ay); b_pt(h0, y0, &bx, &by);
        b_pt(h1, y1, &dx, &dy); b_pt(-h1, y1, &ex, &fy);
        triw(ax, ay, bx, by, dx, dy, c); triw(ax, ay, dx, dy, ex, fy, c);
    }
    { float x, y; b_pt(0, bcy, &x, &y); ellip_ring(x, y, brx * b_sc, bry * b_sc, b_rot, 4.5f * b_sc, C_INK, 28); }
    /* soft highlight on upper-left belly */
    b_ellip(-32, 34, 22, 38, 0.35f, mixc(C_BEE_Y, C_BEE_HL, 0.55f));

    /* 4. Arms */
    float aL = -2.3f + sinf(t * 8.0f + seed) * 0.4f, aR = 2.3f - sinf(t * 8.0f + seed) * 0.4f; /* angle from shoulder where 0 = down? use dx=sin, dy=cos */
    if (move == 1) { aL = -2.6f + sinf(t * 10.0f) * 0.5f; aR = 2.6f - sinf(t * 10.0f) * 0.5f; }
    else if (move == 3) { aL = (sinf(t * 5.0f) > 0) ? -2.2f : -0.9f; aR = (sinf(t * 5.0f) > 0) ? 0.9f : 2.2f; }
    else if (move == 4) { aL = -2.8f; aR = 2.8f; }
    else if (move == 6) { aL = -0.5f + sinf(t * 2.0f) * 0.15f; aR = 0.5f + cosf(t * 2.0f) * 0.15f; }
    else if (move == 7) { aL = -2.9f + sinf(t * 20.0f) * 0.2f; aR = 2.9f + cosf(t * 20.0f) * 0.2f; }
    else if (move == 2) { aL = -1.4f; aR = 1.6f + sinf(t * 8.0f) * 0.4f; }
    float armL = 96.0f, armR = 96.0f;
    float hLx = -80.0f + sinf(aL) * armL, hLy = 40.0f + cosf(aL) * armL;
    float hRx = 80.0f + sinf(aR) * armR, hRy = 40.0f + cosf(aR) * armR;
    b_line(-80, 40, hLx, hLy, 14, C_INK); b_line(80, 40, hRx, hRy, 14, C_INK);
    b_circ_o(hLx, hLy, 15, C_INK, C_INK, 0); b_circ_o(hRx, hRy, 15, C_INK, C_INK, 0);
    if (move == 0 || move == 1 || move == 4) {
        b_circ(hLx - 11, hLy - 10, 5, C_INK); b_circ(hLx, hLy - 14, 5, C_INK); b_circ(hLx + 10, hLy - 10, 5, C_INK);
        b_circ(hRx - 10, hRy - 10, 5, C_INK); b_circ(hRx, hRy - 14, 5, C_INK); b_circ(hRx + 11, hRy - 10, 5, C_INK);
    }

    /* 5. Big fuzzy yellow head + hair tuft */
    b_ellip_o(0, -26, 98, 92, 0, C_BEE_Y, C_INK, 4.5f);
    b_tri(-16, -114, -4, -134, 6, -114, C_BEE_Y);
    b_tri(2, -114, 18, -130, 20, -112, C_BEE_Y);

    /* 6. Antennae with black ball tips */
    float wig = sinf(t * 11.0f + seed) * 10.0f;
    float tipLx = -56 + wig * 0.6f, tipLy = -192 + fabsf(wig) * 0.3f;
    float tipRx = 56 + wig * 0.6f, tipRy = -192 + fabsf(wig) * 0.3f;
    b_line(-30, -108, -42, -152, 8, C_INK); b_line(-42, -152, tipLx, tipLy, 8, C_INK);
    b_line(30, -108, 42, -152, 8, C_INK); b_line(42, -152, tipRx, tipRy, 8, C_INK);
    b_circ_o(tipLx, tipLy, 14, C_INK, C_INK, 0); b_circ_o(tipRx, tipRy, 14, C_INK, C_INK, 0);
    b_circ(tipLx - 4, tipLy - 4, 4, C_BEE_HL); b_circ(tipRx - 4, tipRy - 4, 4, C_BEE_HL);

    /* 7. Eyebrows, blush, big sparkly eyes */
    b_line(-56, -72, -26, -78, 7, C_INK); b_line(26, -78, 56, -72, 7, C_INK);
    b_ellip(-64, -2, 20, 13, 0.12f, C_BLUSH); b_ellip(64, -2, 20, 13, -0.12f, C_BLUSH);
    int blink = (fmodf(t + seed * 1.7f, 3.4f) < 0.13f) || (move == 6 && fmodf(t, 2.3f) < 0.5f);
    for (int side = -1; side <= 1; side += 2) {
        float ex = side * 36.0f, ey = -36.0f;
        if (blink) {
            b_line(ex - 22, ey + 4, ex, ey - 4, 7, C_INK); b_line(ex, ey - 4, ex + 22, ey + 4, 7, C_INK);
        } else {
            b_ellip_o(ex, ey, 27, 33, 0, FX_RGB(255, 253, 245), C_INK, 4);
            b_ellip(ex + side * -3, ey + 3, 20, 26, 0, C_IRIS);
            b_ellip(ex + side * -3, ey + 4, 13, 19, 0, C_INK);
            b_circ(ex - 6, ey - 10, 7.5f, FX_RGB(255, 255, 255));
            b_circ(ex + 7, ey + 12, 3.2f, FX_RGB(255, 255, 255));
        }
    }
    /* 8. Mouth cartoon D-grin via horizontal chord quads (no fan artifact) */
    float open = 0.45f + 0.75f * clamp01(mid_e * 0.8f);
    if (move == 6) open = 0.35f;
    float mry = 16.0f * open + 6.0f, mrx = 25.0f, mcy = 26.0f;
    for (int r = 0; r < 10; r++) {
        float y0 = mcy - mry + 2.0f * mry * r / 10.0f, y1 = mcy - mry + 2.0f * mry * (r + 1) / 10.0f;
        float ym = (y0 + y1) * 0.5f, u = (ym - mcy) / mry;
        float hw = mrx * sqrtf(fmaxf(0.0f, 1.0f - u * u));
        uint32_t mc = (r < 2) ? FX_RGB(255, 255, 255) : ((r >= 7 && open > 0.55f) ? FX_RGB(255, 104, 122) : FX_RGB(72, 14, 22));
        float ax, ay, bx, by, dx, dy, ex, fy;
        b_pt(-hw, y0, &ax, &ay); b_pt(hw, y0, &bx, &by); b_pt(hw, y1, &dx, &dy); b_pt(-hw, y1, &ex, &fy);
        triw(ax, ay, bx, by, dx, dy, mc); triw(ax, ay, dx, dy, ex, fy, mc);
    }

    if (move == 6) {
        /* floating question marks above puzzled bee */
        txt("?", cx - 110, cy - 230 + sinf(t * 3.0f) * 8, 48, C_EC, 1);
        txt("?", cx + 120, cy - 260 + cosf(t * 2.7f) * 10, 68, C_BEE_Y, 1);
    }
}

/* Electric lightning zigzag bolts */
static void bolt(float x1, float y1, float x2, float y2, float seed) {
    float prevx = x1, prevy = y1;
    for (int i = 1; i <= 7; i++) {
        float u = i / 7.0f;
        float nx = lerpf(x1, x2, u) + (i < 7 ? (hash1((uint32_t)(i * 31 + (int)(seed * 97))) - 0.5f) * 70.0f : 0);
        float ny = lerpf(y1, y2, u);
        linew(prevx, prevy, nx, ny, 5, C_EC);
        linew(prevx, prevy, nx, ny, 2, FX_RGB(255, 255, 255));
        prevx = nx; prevy = ny;
    }
}

/* ================= Window renderers ================= */
static void draw_hex(float cx, float cy, float r, float fill_k, uint32_t stroke_c) {
    uint32_t fill = mixc(C_BLACK, C_BEE_Y, fill_k);
    if (fill_k > 0.6f) fill = mixc(C_BEE_Y, C_EC, (fill_k - 0.6f) * 2.5f);
    for (int i = 0; i < 6; i++) {
        float a0 = i * 1.0472f + 0.5236f, a1 = (i + 1) * 1.0472f + 0.5236f;
        if (fill_k > 0.03f) triw(cx, cy, cx + cosf(a0) * r * 0.88f, cy + sinf(a0) * r * 0.88f, cx + cosf(a1) * r * 0.88f, cy + sinf(a1) * r * 0.88f, fill);
        linew(cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, 3, stroke_c);
    }
}

static void render_stage(float t) {
    int sec = section_id(t);
    /* virtual 1920x1080 */

    if (s_avail_n > 0 && ((sec >= 1 && sec <= 3) || (sec >= 6 && sec <= 8))) {
        /* AI dancing bee video on main stage with electric neon frame */
        float phrase_len = BAR_SEC * 4.0f;
        int phrase = (int)floorf((t - BEAT_ORIGIN) / phrase_len); if (phrase < 0) phrase = 0;
        float phrase_t0 = BEAT_ORIGIN + phrase * phrase_len;
        float rate = (sec == 6) ? 1.28f : ((sec == 3) ? 1.12f : 1.0f);
        int clip_slot = (phrase * 3 + sec) % s_avail_n;
        srect(0, 0, 1920, 1080, C_BLACK);
        draw_clip_frame(0, clip_slot, (t - phrase_t0) * rate);

        /* beat-flash neon border */
        float kp = kick_pulse(t);
        uint32_t bc = (kp > 0.45f) ? C_BEE_Y : C_EC;
        rframe(8, 8, 1904, 1064, (kp > 0.45f) ? 10.0f : 5.0f, bc);
        /* corner electric bolts on heavy kick during mega drop */
        if (sec == 6 && kp > 0.65f) {
            bolt(20, 30, 220, 190, t); bolt(1900, 30, 1700, 190, t + 1.0f);
        }
        /* small badge bottom-left */
        srect(24, 992, 740, 64, C_BLACK);
        hazard_strip(24, 988, 740, 6);
        txt(sec_cn(sec), 44, 1028, 34, C_BEE_Y, 0);
        txt("BEE LIVE", 1890, 1028, 34, C_EC, 2);
        return;
    }

    /* Non-video hero moments: vector articulated bee performance */
    srect(0, 0, 1920, 1080, C_BLACK);
    /* radial honey glow rings behind */
    for (int r = 880; r >= 200; r -= 90) {
        ellip_ring(960, 500, r, r * 0.88f, 0, 16, mixc(C_BLACK, C_BEE_D, 0.14f), 36);
    }
    hazard_strip(0, 0, 1920, 18); hazard_strip(0, 1062, 1920, 18);

    if (sec == 0) {
        /* Intro: bee flies in from left, waves wings, title placards */
        float fly = out_cubic(clamp01(t / 3.6f));
        float bx = lerpf(-220.0f, 660.0f, fly), by = 510.0f + sinf(t * 4.0f) * 20.0f;
        draw_bee(bx, by, 1.65f, t, 1, 1.0f);
        srect(1140, 300, 740, 360, C_BLACK);
        placard_draw_box(PL_HORNET, 1500, 420, 110.0f, 700.0f, clamp01((t - 0.4f) / 0.6f));
        placard_draw_box(PL_EN, 1500, 555, 56.0f, 700.0f, clamp01((t - 1.2f) / 0.6f));
        txt("Ajajah!!! · 小蜜蜂蹦迪现场", 1500, 640, 34, C_EC, 1);
        txt("前奏预热：扇动翅膀准备起飞", 960, 960, 34, FX_RGB(170, 176, 190), 1);
    } else if (sec == 4) {
        /* Breakdown: quiet music stops -> confused bee with ? marks & slow head tilt */
        float sway = sinf(t * 1.6f) * 0.12f;
        draw_bee(880, 610, 1.9f, t, 6, sway * 10.0f);
        placard_draw_box(PL_CONFUSED, 960, 78, 70.0f, 920.0f, 1.0f);
        char tm[32]; snprintf(tm, sizeof tm, "蓄力即将开始  %.1fs", fmaxf(0.0f, 86.011f - t));
        srect(620, 142, 680, 46, C_BLACK);
        txt(tm, 960, 166, 34, C_EC, 1);
        txt("音乐怎么突然停了？搓搓小手等等它……", 960, 1022, 32, FX_RGB(165, 172, 186), 1);
    } else if (sec == 5) {
        /* Riser crouch tremble with electric sparks */
        draw_bee(800, 560, 2.2f, t, 7, 2.0f);
        if (fmodf(t, 0.16f) < 0.08f) {
            bolt(400, 200, 720, 420, t); bolt(1200, 160, 920, 420, t + 0.5f);
            bolt(500, 880, 700, 680, t + 1.0f); bolt(1280, 860, 940, 680, t + 2.0f);
        }
        placard_draw_box(PL_READY, 760, 120, 92.0f, 920.0f, 1.0f);
        txt("倒计时进行中，主 DROP 马上起飞！", 760, 1020, 34, C_EC, 1);
    } else if (sec == 9) {
        /* Outro bow & fly away */
        draw_bee(960, 520, 1.9f, t, 8, 1.0f);
        placard_draw_box(PL_END, 960, 170, 90.0f, 900.0f, 1.0f);
        txt("感谢观看 · 小蜜蜂谢幕", 960, 990, 34, C_EC, 1);
    } else {
        /* Fallback if AI clips not ready yet: big dancing bee trio + pop poster scene */
        draw_bee(560, 540, 1.35f, t, (int)floorf(t / BEAT_SEC) % 5, 1.0f);
        draw_bee(960, 500, 1.8f, t, (int)floorf(t / (2 * BEAT_SEC)) % 5, 2.0f);
        draw_bee(1360, 540, 1.35f, t, (int)floorf(t / BEAT_SEC + 2) % 5, 3.0f);
        if (sec == 6) {
            srect(420, 880, 1080, 120, C_BLACK);
            placard_draw_box(PL_DANCEALL, 960, 940, 80.0f, 920.0f, 1.0f);
        }
    }
}

/* Melody piano-roll window: virtual 1280x800 */
static const char *NOTE_NAME[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static void render_melody(float t) {
    srect(0, 0, 1280, 800, FX_RGB(8, 12, 18));
    /* pitch center from active/upcoming notes (deterministic) */
    float sum_m = 0; int cnt_m = 0;
    for (int i = 0; i < N_MEL; i++) {
        if (MEL[i].t >= t - 0.2f && MEL[i].t <= t + 1.2f) { sum_m += MEL[i].midi; cnt_m++; }
    }
    float center = cnt_m ? (sum_m / cnt_m) : 64.0f;
    int p_min = (int)floorf(center) - 21; if (p_min < 24) p_min = 24;
    int n_pitch = 40; /* 40 semitones */
    float r_top = 80.0f, r_bot = 686.0f, row_h = (r_bot - r_top) / n_pitch;
    float kb_w = 94.0f, play_x = 356.0f, px_s = 300.0f;

    /* active pitch lookup */
    int active_midi[16]; int n_am = 0;
    int cur_midi = -1;
    for (int i = 0; i < N_MEL && n_am < 16; i++) {
        if (MEL[i].t <= t && t < MEL[i].t + MEL[i].dur) {
            active_midi[n_am++] = MEL[i].midi;
            if (cur_midi < 0) cur_midi = MEL[i].midi;
        }
    }

    /* grid lanes */
    for (int p = p_min; p < p_min + n_pitch; p++) {
        float y = r_bot - (p - p_min + 1) * row_h;
        int pc = ((p % 12) + 12) % 12;
        int is_black = (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
        srect(kb_w, y, 1280 - kb_w, row_h, is_black ? FX_RGB(14, 20, 28) : FX_RGB(18, 26, 36));
        if (pc == 0) linew(kb_w, y + row_h, 1280, y + row_h, 2, FX_RGB(52, 76, 98));
        /* keyboard key on left */
        float kw = is_black ? kb_w * 0.64f : kb_w - 4.0f;
        int on = 0;
        for (int k = 0; k < n_am; k++) if (active_midi[k] == p) on = 1;
        uint32_t kc = on ? C_BEE_Y : (is_black ? FX_RGB(32, 36, 46) : FX_RGB(206, 214, 224));
        srect(0, y + 1.5f, kw, row_h - 3.0f, kc);
        if (pc == 0) { txt("C", kw - 8, y + row_h * 0.5f + 6, 16, on ? C_BLACK : FX_RGB(70, 80, 90), 2); }
        txt(NOTE_NAME[pc], kw - 6, y + row_h * 0.5f + 5, 16, on ? C_BLACK : FX_RGB(150, 160, 175), 2);
    }
    /* bar & beat vertical grid */
    float win_t0 = t - (play_x - kb_w) / px_s;
    float win_t1 = t + (1280 - play_x) / px_s;
    float first_beat = BEAT_ORIGIN + ceilf((win_t0 - BEAT_ORIGIN) / BEAT_SEC) * BEAT_SEC;
    for (float bt = first_beat; bt < win_t1; bt += BEAT_SEC) {
        float x = play_x + (bt - t) * px_s;
        int beat_no = (int)roundf((bt - BEAT_ORIGIN) / BEAT_SEC);
        int is_bar = ((beat_no % 4) + 4) % 4 == 0;
        if (is_bar) linew(x, r_top, x, r_bot, 3, FX_RGB(70, 96, 120));
        else linew(x, r_top, x, r_bot, 1, FX_RGB(36, 50, 66));
        if (is_bar) { char bs[20]; snprintf(bs, sizeof bs, "%d", beat_no / 4 + 1); txt(bs, x + 8, r_top + 20, 18, FX_RGB(120, 150, 175), 0); }
    }

    /* notes */
    for (int i = 0; i < N_MEL; i++) {
        float nt = MEL[i].t, nd = MEL[i].dur;
        if (nt + nd < win_t0) continue;
        if (nt > win_t1) break;
        int p = MEL[i].midi;
        if (p < p_min || p >= p_min + n_pitch) continue;
        float nx = play_x + (nt - t) * px_s;
        float nw = fmaxf(8.0f, nd * px_s - 4.0f);
        float ny = r_bot - (p - p_min + 1) * row_h;
        int on = (nt <= t && t < nt + nd);
        uint32_t nc = on ? C_BEE_Y : (p % 2 ? FX_RGB(255, 100, 170) : FX_RGB(45, 225, 255));
        if (nt + nd < t) nc = mixc(FX_RGB(8, 12, 18), nc, 0.32f);
        srect(nx, ny + 2.0f, nw, row_h - 4.0f, nc);
        if (on) {
            srect(nx - 6, ny - 3, nw + 12, row_h + 6, mixc(nc, C_EC, 0.4f)); /* glow halo */
            srect(nx, ny + 2.0f, nw, row_h - 4.0f, C_BEE_Y);
        }
    }
    /* playhead line */
    srect(play_x - 3, r_top, 6, r_bot - r_top, C_MG);
    triw(play_x - 14, r_top, play_x + 14, r_top, play_x, r_top + 18, C_MG);

    /* header bar */
    srect(0, 0, 1280, 76, FX_RGB(4, 7, 12));
    hazard_strip(0, 72, 1280, 4);
    txt("Melody · 旋律钢琴卷帘", 22, 38, 34, C_BEE_Y, 0);
    char info[80];
    if (cur_midi >= 0) {
        int pc = ((cur_midi % 12) + 12) % 12;
        snprintf(info, sizeof info, "音符 %s%d  (MIDI %d)", NOTE_NAME[pc], cur_midi / 12 - 1, cur_midi);
        txt(info, 1260, 38, 34, C_EC, 2);
    } else {
        snprintf(info, sizeof info, "鼓点驱动  %d BPM", (int)BPM_F);
        txt(info, 1260, 38, 34, C_EC, 2);
    }

    /* bottom live waveform trace */
    srect(0, 686, 1280, 114, FX_RGB(4, 7, 12));
    float prevy = 742.0f;
    for (int i = 0; i <= 120; i++) {
        float tt = t - 0.5f + i * (1.0f / 120.0f);
        float v = env_val(ENV_MID, tt) * sinf(i * 0.72f + t * 40.0f) * 34.0f + env_val(ENV_HIGH, tt) * 14.0f * cosf(i * 1.4f - t * 50.0f);
        float yy = 742.0f - v;
        float xx = i * (1280.0f / 120.0f);
        if (i > 0) linew((i - 1) * (1280.0f / 120.0f), prevy, xx, yy, 3, i % 2 ? C_EC : C_BEE_Y);
        prevy = yy;
    }
}

/* Hexagon hive window: virtual 960x600 */
static void render_hive(float t) {
    srect(0, 0, 960, 600, C_BLACK);
    hazard_strip(0, 0, 960, 10);
    txt("蜂巢能量 · HIVE", 24, 38, 30, C_BEE_Y, 0);
    float cx = 480, cy = 310;
    int cols = 11, rows = 7;
    float hr = 40.0f;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            float hx = 80.0f + c * (hr * 1.73f) + (r % 2 ? hr * 0.866f : 0);
            float hy = 120.0f + r * (hr * 1.5f);
            float dist = sqrtf((hx - cx) * (hx - cx) + (hy - cy) * (hy - cy));
            float wave = 0.5f + 0.5f * sinf(dist * 0.03f - t * 12.0f);
            int band = (int)fmodf((c * 2 + r * 3), 16.0f);
            float fv = env_val(ENV_B16[band], t);
            float k = clamp01(wave * 0.35f + fv * 0.85f);
            draw_hex(hx, hy, hr, k, mixc(C_BEE_D, C_EC, k * 0.6f));
        }
    }
    /* center BPM badge */
    ellip_poly(cx, cy, 108, 98, 0, C_BLACK, 24);
    ellip_ring(cx, cy, 108, 98, 0, 5, C_BEE_Y, 24);
    txt("192", cx, cy - 8, 68, C_BEE_Y, 1);
    txt("BPM 电音蜂", cx, cy + 48, 24, C_EC, 1);
}

/* Bee Cam 2 window: virtual 1280x800 */
static void render_cam2(float t) {
    srect(0, 0, 1280, 800, C_BLACK);
    int block = (int)floorf(t / (BAR_SEC * 2.0f));
    if (s_avail_n >= 1 && (block % 2 == 0)) {
        int cslot = s_avail_n >= 2 ? ((block / 2 + 1) % s_avail_n) : 0;
        draw_clip_frame(1, cslot, t * 1.0f + 1.3f);
        rframe(6, 6, 1268, 788, 6, C_BEE_Y);
        srect(24, 24, 330, 62, C_BLACK);
        float blink = fmodf(t, 0.8f) < 0.4f ? 1.0f : 0.25f;
        ellip_poly(58, 55, 14, 14, 0, mixc(C_BLACK, FX_RGB(255, 40, 60), blink), 14);
        txt("BEE CAM 2 · 副机位", 84, 56, 28, C_BEE_Y, 0);
        srect(24, 726, 330, 52, C_BLACK);
        char tc[40]; snprintf(tc, sizeof tc, "T+ %06.2fs", t);
        txt(tc, 40, 752, 28, C_EC, 0);
    } else {
        /* Pose-swap dance on pure black background — clean black card edge invisible */
        int beat_half = (int)floorf((t - BEAT_ORIGIN) / HALF_BEAT);
        int p = ((beat_half * 3) + block) % 4;
        float ph = (t - BEAT_ORIGIN) / HALF_BEAT; ph -= floorf(ph);
        float bnc = sinf(ph * 3.14159f);
        hazard_strip(0, 0, 1280, 14); hazard_strip(0, 786, 1280, 14);
        /* glow halo circles behind bee sprite */
        for (int r = 340; r >= 180; r -= 40) ellip_ring(640, 400, r, r, 0, 14, mixc(C_BLACK, (p % 2 ? C_EC : C_BEE_Y), 0.12f + 0.05f * bnc), 32);
        draw_pose_sprite(p, 640, 400 - bnc * 26.0f, 680.0f, 1.0f + 0.08f * bnc, 1.0f - 0.06f * bnc);
        srect(420, 706, 440, 56, C_BLACK);
        txt("AI 小蜜蜂 · 节拍舞姿连拍", 640, 734, 28, C_BEE_Y, 1);
    }
}

/* CHAP modal: virtual 1520x840 */
static void render_chap(float t, int sub) {
    srect(0, 0, 1520, 840, C_BLACK);
    hazard_strip(0, 0, 1520, 22); hazard_strip(0, 818, 1520, 22);
    rframe(18, 18, 1484, 804, 6, C_BEE_Y);
    if (sub == 1) {
        /* 4-3-2-1 countdown 86.011..91.011 (bar = 1.25s) */
        int step = (int)floorf((t - 86.011f) / BAR_SEC); /* 0..3 */
        int num = 4 - step; if (num < 1) num = 1;
        float ph = ((t - 86.011f) - step * BAR_SEC) / BAR_SEC;
        char ns[8]; snprintf(ns, sizeof ns, "%d", num);
        ellip_ring(760, 420, 300 - ph * 90, 300 - ph * 90, 0, 12, C_EC, 40);
        ellip_poly(760, 420, 230, 230, 0, FX_RGB(20, 16, 4), 32);
        txt(ns, 760, 430, 144, C_BEE_Y, 1);
        txt("主 DROP 倒计时 · 小蜜蜂蓄力中", 760, 128, 34, C_EC, 1);
        placard_draw_box(PL_READY, 760, 726, 66.0f, 900.0f, 1.0f);
    } else if (sub == 2) {
        placard_draw_box(PL_MEGA, 760, 300, 108.0f, 1280.0f, 1.0f);
        placard_draw_box(PL_DANCEALL, 760, 510, 96.0f, 1100.0f, 1.0f);
        txt("91.011s · 全曲最高能段起飞", 760, 660, 34, C_EC, 1);
    } else {
        placard_draw_box(PL_BEEOUT, 760, 340, 110.0f, 1240.0f, 1.0f);
        placard_draw_box(PL_DANCEALL, 760, 560, 86.0f, 1100.0f, 1.0f);
    }
}

/* Bottom beat bar: virtual 1280x124 */
static void render_bar(float t) {
    int sec = section_id(t);
    srect(0, 0, 1280, 124, C_BLACK);
    hazard_strip(0, 0, 1280, 6); hazard_strip(0, 118, 1280, 6);
    /* beat dots 4 per bar */
    float beat_pos = (t - BEAT_ORIGIN) / BEAT_SEC;
    int bi = (int)floorf(beat_pos); int cur_b = ((bi % 4) + 4) % 4;
    for (int i = 0; i < 4; i++) {
        int on = (i == cur_b);
        ellip_poly(44 + i * 40, 60, on ? 15 : 10, on ? 15 : 10, 0, on ? C_BEE_Y : FX_RGB(60, 58, 48), 16);
    }
    txt("electric hornet", 210, 44, 34, C_BEE_Y, 0);
    txt("Ajajah!!!", 210, 92, 24, C_EC, 0);
    /* mini spectrum bars center-right */
    for (int i = 0; i < 24; i++) {
        float v = env_val(ENV_B16[i % 16], t);
        float h = 8 + v * 72;
        srect(490 + i * 16, 108 - h, 11, h, SPEC[i % 16]);
    }
    txt(sec_cn(sec), 1250, 60, 34, C_BEE_Y, 2);
}

static void cb_stage(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1920, 1080); stack_reset_clip(); render_stage(g_t); }
static void cb_mel(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1280, 800); stack_reset_clip(); render_melody(g_t); }
static void cb_hive(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 960, 600); stack_reset_clip(); render_hive(g_t); }
static void cb_cam(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1280, 800); stack_reset_clip(); render_cam2(g_t); }
static int s_chap_sub = 0;
static void cb_chap(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1520, 840); stack_reset_clip(); render_chap(g_t, s_chap_sub); }
static void cb_bar(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1280, 124); stack_reset_clip(); render_bar(g_t); }

static void (*const WIN_CBS[NW])(fx_widget_t *, void *) = { cb_stage, cb_mel, cb_hive, cb_cam, cb_chap, cb_bar };

static void render_visible_windows(float t, WinPos wp[NW]) {
    g_t = t;
    s_chap_sub = wp[W_CHAP].sub;
    for (int i = 0; i < NW; i++) {
        if (!wp[i].vis || s_win_id[i] < 0) continue;
        fxtk_win_begin(s_win_id[i]);
        fx_root_select(s_roots[i]);
        fx_repaint();
        fx_poll();
        fxtk_win_end(s_win_id[i]);
    }
}

static void destroy_all_windows(void) {
    for (int i = 0; i < NW; i++) {
        if (s_win_id[i] >= 0 && fxtk_win_alive(s_win_id[i])) fxtk_win_destroy(s_win_id[i]);
        s_win_id[i] = -1;
    }
    fxtk_win_poll();
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    placards_init();
    load_poses();
    scan_clips_once();
    load_clips_step(1200); /* pre-load already-present clip frames quickly at startup */

    double t0 = 0.0;
    int want_audio = (getenv("DA_AUDIO") && getenv("DA_AUDIO")[0] == '1') ? 1 : 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--sound") == 0) {
            want_audio = 1;
            if (i + 1 < argc) { char *end = NULL; double v = strtod(argv[i + 1], &end); if (end && *end == 0 && v >= 0) { t0 = v; i++; } }
        } else {
            char *end = NULL; double v = strtod(argv[i], &end);
            if (end && *end == 0 && v >= 0) t0 = v;
        }
    }
    if (getenv("EH_T0")) t0 = atof(getenv("EH_T0"));
    if (getenv("EH_AUDIO")) want_audio = atoi(getenv("EH_AUDIO"));

    fxtk_mw_register();
    if (fxtk_win_init() != 0) { fprintf(stderr, "[eh-mw] fxtk_win_init failed\n"); return 1; }

    for (int i = 0; i < NW; i++) {
        s_win_id[i] = fxtk_win_create_ex(WIN_W[i], WIN_H[i], 40 + i * 30, 40 + i * 30, WIN_TITLE[i], FXTK_WIN_BORDERLESS);
        if (s_win_id[i] < 0) { fprintf(stderr, "[eh-mw] create win %d failed\n", i); destroy_all_windows(); return 1; }
        s_roots[i] = fx_root_new();
        fx_root_select(s_roots[i]);
        fx_parent(s_roots[i]);
        fx_set_design_pixel(1920, 1080);
        fx_canvas_new(pixel("0,0", "1920,1080"), name("cv"), anim(1), call(WIN_CBS[i]));
        fx_parent(NULL);
        fx_root_select(NULL);
    }

#ifdef _WIN32
    strip_topmost_all();
#endif

    s_t_cur = t0;
    for (int i = 0; i < NW; i++) s_prev_x[i] = s_prev_y[i] = -99999, s_prev_vis[i] = -1;
    WinPos wp0[NW]; compute_winpos((float)t0, wp0);
    apply_win_states((float)t0, wp0);
    render_visible_windows((float)t0, wp0);

#ifndef _WIN32
    const char *stills_e = getenv("DA_STILL_TIMES");
    if (stills_e) {
        Display *cdpy = XOpenDisplay(NULL);
        Window rootw = cdpy ? RootWindow(cdpy, DefaultScreen(cdpy)) : 0;
        if (cdpy) { XSetWindowBackground(cdpy, rootw, 0x00000000UL); XClearWindow(cdpy, rootw); XSync(cdpy, False); }
        const char *dirb = getenv("DA_STILL_DIR") ? getenv("DA_STILL_DIR") : "/tmp";
        char buf[1024]; snprintf(buf, sizeof(buf), "%s", stills_e);
        unsigned char *rgb = (unsigned char *)malloc((size_t)1920 * 1080 * 3);
        int idx = 0; char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            float t = (float)atof(tok);
            load_clips_step(600);
            WinPos wp[NW]; compute_winpos(t, wp);
            apply_win_states(t, wp);
            render_visible_windows(t, wp);
            fx_sleep_ms(30);
            XSync(cdpy, False); XSync(cdpy, False);
            XImage *im = XGetImage(cdpy, rootw, 0, 0, 1920, 1080, AllPlanes, ZPixmap);
            if (!im) continue;
            for (int y = 0; y < 1080; y++) for (int x = 0; x < 1920; x++) {
                unsigned long px = XGetPixel(im, x, y);
                size_t o = ((size_t)y * 1920 + x) * 3;
                rgb[o] = (unsigned char)((px >> 16) & 255); rgb[o+1] = (unsigned char)((px >> 8) & 255); rgb[o+2] = (unsigned char)(px & 255);
            }
            XDestroyImage(im);
            char path[600]; snprintf(path, sizeof(path), "%s/s_%02d.ppm", dirb, idx);
            FILE *fp = fopen(path, "wb");
            if (fp) { fprintf(fp, "P6\n1920 1080\n255\n"); fwrite(rgb, 1, (size_t)1920 * 1080 * 3, fp); fclose(fp); }
            idx++;
        }
        free(rgb); if (cdpy) XCloseDisplay(cdpy);
        destroy_all_windows();
        return 0;
    }

    signal(SIGTERM, on_stop_sig);
    signal(SIGINT, on_stop_sig);
    signal(SIGHUP, on_stop_sig);
    Display *qdpy = XOpenDisplay(NULL);
    Window qroot = qdpy ? DefaultRootWindow(qdpy) : 0;
#else
    SetConsoleCtrlHandler(on_ctrl_handler, TRUE);
#endif

    s_want_audio = want_audio;
    s_paused = 0;
#ifdef _WIN32
    if (s_want_audio) { if (!init_win_audio()) s_want_audio = 0; else mci_play_at(t0); }
#else
    if (!resolve_file("assets/audio/audio.wav", "audio.wav", s_audio_path, sizeof s_audio_path)) snprintf(s_audio_path, sizeof s_audio_path, "assets/audio/audio.wav");
    if (s_want_audio) start_ffplay_at(t0);
#endif

    double last_t = fxtk_win_time();
    int lk = -1, prev_b3 = 0, frame_cnt = 0;
    while (!fxtk_win_quit() && !s_stop_flag) {
        fxtk_win_poll();
        /* hot-load newly arrived AI clips progressively */
        if ((++frame_cnt % 20) == 0) {
            if (!s_discover_done) scan_clips_once();
            if (s_avail_n > 0) { int all_done = 1; for (int i = 0; i < MAX_CLIPS; i++) if (s_clips[i].discovered && !s_clips[i].done) all_done = 0; if (all_done) s_discover_done = 1; }
        }
        load_clips_step(16);

        double now = fxtk_win_time();
        double dt = now - last_t; last_t = now;
        if (dt < 0 || dt > 0.1) dt = 0.0;
        if (!s_paused) s_t_cur += dt;
        double t_cur = s_t_cur;

        if (t_cur >= SONG_DUR - 0.05) { t_cur = 0.0; s_t_cur = 0.0; if (s_want_audio) audio_play_or_restart(0.0); }
        if (s_want_audio && !s_paused) {
#ifdef _WIN32
            double p = audio_pos_sec();
            if (p > 0.01) { double e = p - t_cur; if (e > 0.08 || e < -0.08) { t_cur += e * 0.2; s_t_cur = t_cur; } }
#else
            int st = 0; pid_t r = waitpid(audio_pid, &st, WNOHANG);
            if (r > 0) { audio_pid = -1; audio_play_or_restart(t_cur); }
#endif
        }

        fx_keyev_t ev = fx_last_key();
        int ch0 = (int)ev.utf8[0];
        if (ev.down && ev.key != lk) {
            if (ev.key == 32 || ev.key == FX_KEY_RETURN) { s_paused = !s_paused; if (s_want_audio) audio_set_pause(s_paused); }
            else if (ev.key == FX_KEY_ESCAPE || ch0 == 'q' || ch0 == 'Q') break;
            else if (ev.key == FX_KEY_LEFT || ev.key == FX_KEY_RIGHT) {
                t_cur += (ev.key == FX_KEY_LEFT) ? -5.0 : 5.0;
                if (t_cur < 0) t_cur = 0; if (t_cur > SONG_DUR - 1) t_cur = (double)(SONG_DUR - 1);
                s_t_cur = t_cur; if (s_want_audio) audio_play_or_restart(t_cur);
            } else if (ch0 >= '1' && ch0 <= '6') {
                static const float chap[6] = { 0.0f, 10.699f, 32.0f, 72.0f, 86.011f, 91.011f };
                t_cur = chap[ch0 - '1']; s_t_cur = t_cur; if (s_want_audio) audio_play_or_restart(t_cur);
            }
        }
        if (ev.down) lk = ev.key; else lk = -1;

#ifdef _WIN32
        if ((frame_cnt % 30) == 0) strip_topmost_all();
        if (getenv("EH_DEBUG") && t_cur >= 2.5 && t_cur < 4.5) {
            static int logged = 0;
            if (!logged) { logged = 1; fprintf(stderr, "[dbg-win] MCI pos=%.3f topmost_left=%d avail_clips=%d\n", audio_pos_sec(), count_topmost(), s_avail_n); }
        }
        {
            POINT pt; GetCursorPos(&pt); int over_us = 0;
            for (int i = 0; i < NW; i++) if (s_prev_vis[i] == 1 && pt.x >= s_prev_x[i] && pt.x <= s_prev_x[i] + WIN_W[i] && pt.y >= s_prev_y[i] && pt.y <= s_prev_y[i] + WIN_H[i]) over_us = 1;
            int b3 = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) ? 1 : 0;
            if (b3 && !prev_b3 && over_us) break; prev_b3 = b3;
        }
#else
        if (qdpy && qroot) {
            Window rr = 0, child = 0; int rx = 0, ry = 0, wx = 0, wy = 0; unsigned int mask = 0;
            if (XQueryPointer(qdpy, qroot, &rr, &child, &rx, &ry, &wx, &wy, &mask)) {
                int over_us = 0;
                for (int i = 0; i < NW; i++) {
                    if (s_win_id[i] < 0 || !fxtk_win_alive(s_win_id[i])) continue;
                    if (rx >= s_prev_x[i] && rx <= s_prev_x[i] + WIN_W[i] && ry >= s_prev_y[i] && ry <= s_prev_y[i] + WIN_H[i] && s_prev_vis[i] == 1) over_us = 1;
                }
                int b3 = (mask & Button3Mask) ? 1 : 0;
                if (b3 && !prev_b3 && over_us) break; prev_b3 = b3;
            }
        }
#endif

        WinPos wp[NW]; compute_winpos((float)t_cur, wp);
        apply_win_states((float)t_cur, wp);
        render_visible_windows((float)t_cur, wp);
        fx_sleep_ms(8);
    }

    stop_audio();
    destroy_all_windows();
#ifndef _WIN32
    if (qdpy) XCloseDisplay(qdpy);
#endif
    return 0;
}
