/* da_mw.c — Dream Away (DJ Noriken & DJ Genki feat. Yukacco) real-time 6-native-window BGA
 * Pure live multi-window (no MP4 output). Audio pre-baked to 48kHz 16-bit PCM audio.wav alongside project.
 * Windows: native winmm MCI playback (no external player needed) + WS_EX_TOPMOST stripped (never covers desktop permanently).
 * Linux: ffplay external audio with SIGSTOP/SIGCONT & self-heal on exit.
 * Group exit (all 6 windows together): right-click any MV window / Esc / Q / Ctrl+C / close terminal (SIGHUP).
 */
#define _POSIX_C_SOURCE 200809L
#include "draw_base.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "placards.h"

#include "fxtk_win.h"
#include "fxtk_mw.h"

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <wchar.h>
#include <stdarg.h>
#else
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#define NW 6
enum { W_STAGE = 0, W_PRISM = 1, W_WAVE = 2, W_PLATE = 3, W_CHAP = 4, W_LYRIC = 5 };
static const int WIN_W[NW] = { 1152, 576, 432, 576, 760, 1280 };
static const int WIN_H[NW] = { 648, 360, 270, 360, 420, 124 };
static const char *WIN_TITLE[NW] = {
    "Dream Away // STAGE", "Spectrum // BENCH", "Interference // WAVE",
    "Optical Plate // ART", "Chapter // PLACARD", "LYRICS // Dream Away",
};

static int s_win_id[NW] = { -1, -1, -1, -1, -1, -1 };
static fx_widget_t *s_roots[NW] = { NULL };
static int s_prev_x[NW], s_prev_y[NW], s_prev_vis[NW];
static int s_last_ord[NW] = { -1, -1, -1, -1, -1, -1 };
static int s_z_dirty = 1, s_vis_gen = 0, s_alert_vis = 0;
static volatile int s_stop_flag = 0;
static fx_image_t *s_album = NULL;

typedef struct { float x, y; int vis, sub; } WinPos;

/* Formation presets matching [STAGE, PRISM, WAVE, PLATE, CHAP] sizes */
static const float SP[8][5][2] = {
    { {16, 16},    {1240, 452}, {24, 616},   {1256, 20},  {580, 210} },
    { {748, 16},   {16, 452},   {1416, 616}, {16, 24},    {580, 210} },
    { {360, 264},  {16, 20},    {24, 616},   {1264, 20},  {580, 210} },
    { {384, 272},  {16, 16},    {1420, 24},  {1256, 512}, {580, 210} },
    { {16, 44},    {1272, 16},  {1416, 616}, {12, 520},   {580, 210} },
    { {384, 12},   {16, 520},   {1380, 616}, {1268, 504}, {580, 210} },
    { {768, 96},   {12, 40},    {12, 616},   {12, 520},   {580, 210} },
    { {16, 268},   {1268, 16},  {1416, 616}, {16, 16},    {580, 210} },
};

static void on_stop_sig(int sig) { (void)sig; s_stop_flag = 1; }
#ifdef _WIN32
static BOOL WINAPI on_ctrl_handler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_CLOSE_EVENT || type == CTRL_BREAK_EVENT) { s_stop_flag = 1; return TRUE; }
    return FALSE;
}
#endif

/* ---- asset path resolution (works regardless of cwd, and with flat dist_win layout) ---- */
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
static int find_asset(const char *rel, const char *base_name, char *out, size_t cap) {
    char exe_dir[1024], cand[1400];
    FILE *fp = fopen(rel, "rb");
    if (fp) { fclose(fp); snprintf(out, cap, "%s", rel); return 1; }
    get_exe_dir(exe_dir, sizeof exe_dir);
    snprintf(cand, sizeof cand, "%s/%s", exe_dir, base_name);
    fp = fopen(cand, "rb"); if (fp) { fclose(fp); snprintf(out, cap, "%s", cand); return 1; }
    snprintf(cand, sizeof cand, "%s/%s", exe_dir, rel);
    fp = fopen(cand, "rb"); if (fp) { fclose(fp); snprintf(out, cap, "%s", cand); return 1; }
    snprintf(cand, sizeof cand, "%s", rel);
    snprintf(out, cap, "%s", rel);
    return 0;
}

static void load_album(void) {
    char path[1200];
    find_asset("assets/album.ppm", "album.ppm", path, sizeof path);
    FILE *fp = fopen(path, "rb"); if (!fp) return;
    char magic[4]; int w = 0, h = 0, mx = 0;
    if (fscanf(fp, "%3s %d %d %d", magic, &w, &h, &mx) != 4) { fclose(fp); return; }
    fgetc(fp);
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096) { fclose(fp); return; }
    unsigned char *buf = (unsigned char *)malloc((size_t)w * h * 3);
    if (!buf || fread(buf, 1, (size_t)w * h * 3, fp) != (size_t)w * h * 3) { free(buf); fclose(fp); return; }
    fclose(fp);
    s_album = fx_image_create(w, h);
    if (s_album) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        size_t o = ((size_t)y * w + x) * 3;
        s_album->px[y * w + x] = FX_RGB(buf[o], buf[o + 1], buf[o + 2]);
    }
    free(buf);
}

/* ================= Audio engine (pre-baked audio.wav) ================= */
static double s_t_cur = 0.0;
static int s_want_audio = 0, s_paused = 0;
#ifndef _WIN32
static pid_t audio_pid = -1;
static char s_audio_path[1200] = "assets/audio/audio.wav";

static void start_ffplay_at(double t) {
    if (audio_pid > 0) { kill(audio_pid, SIGKILL); waitpid(audio_pid, NULL, 0); audio_pid = -1; }
    if (t < 0) t = 0;
    char ts[32]; snprintf(ts, sizeof(ts), "%.3f", t);
    audio_pid = fork();
    if (audio_pid == 0) {
        setenv("SDL_AUDIODRIVER", "pulseaudio", 1);
        setenv("PULSE_LATENCY_MSEC", "60", 1);
        execlp("ffplay", "ffplay", "-nodisp", "-autoexit", "-loglevel", "error", "-ss", ts, s_audio_path, (char *)NULL);
        _exit(127);
    }
}
static void stop_audio(void) {
    if (audio_pid > 0) { kill(audio_pid, SIGKILL); waitpid(audio_pid, NULL, 0); audio_pid = -1; }
}
static void audio_play_or_restart(double t) { start_ffplay_at(t); }
static void audio_set_pause(int paused) {
    if (audio_pid > 0) kill(audio_pid, paused ? SIGSTOP : SIGCONT);
}
#else
static wchar_t s_audio_wpath[1100] = L"audio.wav";
static void mci_exec(const wchar_t *cmd) { mciSendStringW(cmd, NULL, 0, NULL); }
static void mci_play_at(double sec) {
    wchar_t cmd[128];
    if (sec < 0) sec = 0;
    int ms = (int)(sec * 1000.0);
    swprintf(cmd, 128, L"play da_au from %d", ms);
    mci_exec(cmd);
}
static void stop_audio(void) { mci_exec(L"stop da_au"); mci_exec(L"close da_au"); }
static void audio_play_or_restart(double t) { mci_play_at(t); }
static void audio_set_pause(int paused) {
    if (paused) mci_exec(L"pause da_au");
    else { mci_exec(L"resume da_au"); mci_play_at(s_t_cur); }
}
static double audio_pos_sec(void) {
    wchar_t buf[64] = L"0", cmd[64] = L"status da_au position";
    mciSendStringW(cmd, buf, 63, NULL);
    return (double)wcstol(buf, NULL, 10) / 1000.0;
}
static int init_win_audio(void) {
    char apath[1200];
    find_asset("assets/audio/audio.wav", "audio.wav", apath, sizeof apath);
    MultiByteToWideChar(CP_UTF8, 0, apath, -1, s_audio_wpath, 1100);
    wchar_t cmd[1300];
    mci_exec(L"close da_au");
    swprintf(cmd, 1300, L"open \"%ls\" type waveaudio alias da_au", s_audio_wpath);
    MCIERROR err = mciSendStringW(cmd, NULL, 0, NULL);
    if (err != 0) {
        fprintf(stderr, "[audio-win] MCI open failed err=%lu\n", (unsigned long)err);
        return 0;
    }
    mci_exec(L"set da_au time format ms");
    fprintf(stderr, "[audio-win] MCI waveaudio opened: %ls\n", s_audio_wpath);
    return 1;
}
#endif

/* ================= Section & lyric helpers ================= */
static int section_id(float t) {
    if (t < 13.705f) return 0;
    if (t < 34.705f) return 1;
    if (t < 56.372f) return 2;
    if (t < 100.705f) return 3;
    if (t < 120.705f) return 4;
    if (t < 141.705f) return 5;
    if (t < 182.705f) return 6;
    if (t < 208.872f) return 7;
    if (t < 222.705f) return 8;
    return 9;
}
static const char *section_code(int sec) {
    static const char *N[10] = { "INTRO", "VERSE I", "BUILD UP", "DROP I", "INTERLUDE", "REFRAIN", "DROP II", "FINALE", "AFTERGLOW", "END PLATE" };
    return N[sec % 10];
}
static int active_lyric(float t) {
    for (int i = 0; i < N_LYR; i++) {
        if (t >= LYR[i].t - 0.04f && t < LYR[i].t + LYR[i].dur) return i;
    }
    return -1;
}

/* Chapter card / hook pop-up schedule: returns 0 none, 1 chap1, 2 chap2, 3 chap3, 4 hook1, 5 hook2, 6 hook3 */
static int chap_event(float t) {
    if (t >= 12.705f && t < 13.705f) return 1;
    if (t >= 102.372f && t < 103.705f) return 2;
    if (t >= 182.705f && t < 184.038f) return 3;
    if (t >= 56.372f && t < 58.705f) return 4;
    if (t >= 141.705f && t < 144.039f) return 5;
    if (t >= 205.372f && t < 207.872f) return 6;
    return 0;
}

static void compute_winpos(float t, WinPos wp[NW]) {
    int sec = section_id(t);
    int slot = 0, pslot = 0;
    float gk = 1.0f;
    float beat = BEAT_SEC, orig = BEAT_ORIGIN;

    if (sec == 0) {
        slot = 5; pslot = 5; gk = 1.0f;
        wp[W_STAGE].x = 384; wp[W_STAGE].y = 110;
        int fade_in = (t > 5.2f);
        wp[W_STAGE].vis = 1;
        wp[W_PRISM].vis = fade_in ? 1 : 0; wp[W_PRISM].x = 1240; wp[W_PRISM].y = 460;
        wp[W_WAVE].vis = fade_in ? 1 : 0; wp[W_WAVE].x = 1268; wp[W_WAVE].y = 24;
        wp[W_PLATE].vis = (t > 7.4f) ? 1 : 0; wp[W_PLATE].x = 16; wp[W_PLATE].y = 520;
        wp[W_CHAP].vis = 0;
        float g2 = out_cubic(clamp01((t - 5.2f) / 0.5f));
        wp[W_PRISM].y = lerpf(900, 452, g2);
        for (int i = 0; i < 5; i++) wp[i].sub = 0;
    } else {
        float period = 2 * beat; /* default 2-beat change */
        int arr_id = 0;
        const int *cseq = NULL; int nseq = 0;
        static const int SEQ_VERSE[4] = { 0, 4, 1, 5 };
        static const int SEQ_BUILD[4] = { 2, 4, 6, 7 };
        static const int SEQ_DROP[8] = { 0, 5, 2, 4, 3, 6, 1, 7 };
        static const int SEQ_BREAK[4] = { 0, 5, 1, 7 };
        static const int SEQ_CHORUS[6] = { 0, 5, 2, 3, 6, 4 };
        static const int SEQ_OUTRO[2] = { 5, 0 };

        if (sec == 1) { period = 8 * beat; cseq = SEQ_VERSE; nseq = 4; }
        else if (sec == 2) { period = 4 * beat; cseq = SEQ_BUILD; nseq = 4; }
        else if (sec == 3 || sec == 6) { period = 2 * beat; cseq = SEQ_DROP; nseq = 8; }
        else if (sec == 4) { period = 8 * beat; cseq = SEQ_BREAK; nseq = 4; }
        else if (sec == 5) { period = 4 * beat; cseq = SEQ_CHORUS; nseq = 6; }
        else { period = 16 * beat; cseq = SEQ_OUTRO; nseq = 2; }

        /* sub-grid inside drop: faster 1-beat swap during last bar of 8-beat group */
        float rel = t - orig;
        int beat_idx = (int)floorf(rel / beat);
        if ((sec == 3 || sec == 6) && (beat_idx % 16) >= 14) period = beat;

        float gpos = rel / period;
        int idx = (int)floorf(gpos); if (idx < 0) idx = 0;
        float frac = gpos - floorf(gpos);
        slot = cseq[idx % nseq]; pslot = cseq[(idx > 0 ? idx - 1 : 0) % nseq];
        float glide_t = (sec == 3 || sec == 6) ? 0.15f : 0.24f;
        gk = out_cubic(clamp01((frac * period) / glide_t));
        arr_id = idx; (void)arr_id;

        int hero_vis[5] = { 1, 1, 1, 1, 1 };
        if (sec == 1 && (idx % 3 == 1)) hero_vis[2] = 0;
        if (sec == 4 && (idx % 2 == 0)) { hero_vis[1] = 1; hero_vis[2] = 0; hero_vis[3] = 1; }
        if (sec == 8) { hero_vis[2] = (t < 213.5f); hero_vis[1] = (t < 216.5f); hero_vis[3] = (t < 219.0f); }

        for (int k = 0; k < 5; k++) {
            float bx0 = SP[pslot][k][0], by0 = SP[pslot][k][1];
            if (!hero_vis[k]) { bx0 = SP[slot][k][0]; by0 = SP[slot][k][1]; }
            float bx = lerpf(bx0, SP[slot][k][0], gk);
            float by = lerpf(by0, SP[slot][k][1], gk);
            wp[k].vis = hero_vis[k];
            wp[k].x = bx + sinf(t * 2.2f + k * 1.7f) * 12.0f;
            wp[k].y = by + cosf(t * 1.9f + k * 2.3f) * 9.0f;
            wp[k].sub = 0;
        }
        /* Kick-hop dance on satellites */
        float kp = kick_pulse(t);
        float hop = (sec == 3 || sec == 6 || sec == 7) ? 15.0f : 6.0f;
        for (int k = 0; k < 5; k++) {
            if (!wp[k].vis) continue;
            wp[k].y -= kp * hop;
            wp[k].x = clampf(wp[k].x, 4.0f, 1920.0f - WIN_W[k] - 4.0f);
            wp[k].y = clampf(wp[k].y, 4.0f, 924.0f - WIN_H[k]);
        }
        wp[W_CHAP].vis = 0;
    }

    /* Keep Stage bottom Chinese lyric strip clear of satellites whenever lyric band is shown */
    if (wp[W_STAGE].vis && chap_event(t) == 0 && (active_lyric(t) >= 0 || sec == 3 || sec == 6 || sec == 7)) {
        float bx0 = wp[W_STAGE].x + 110.0f, bx1 = wp[W_STAGE].x + WIN_W[W_STAGE] - 110.0f;
        float by0 = wp[W_STAGE].y + WIN_H[W_STAGE] * 0.68f, by1 = wp[W_STAGE].y + WIN_H[W_STAGE] * 0.92f;
        float cx0 = wp[W_STAGE].x + WIN_W[W_STAGE] * 0.28f, cx1 = wp[W_STAGE].x + WIN_W[W_STAGE] * 0.72f;
        float cy0 = wp[W_STAGE].y + WIN_H[W_STAGE] * 0.18f, cy1 = wp[W_STAGE].y + WIN_H[W_STAGE] * 0.62f;
        static const float CAND[10][2] = {
            {1256, 16}, {16, 616}, {1272, 16}, {16, 520}, {1264, 20}, {1380, 616}, {24, 616}, {1256, 512}, {16, 24}, {1416, 616}
        };
        int sat[3] = { W_PRISM, W_WAVE, W_PLATE };
        for (int si = 0; si < 3; si++) {
            int k = sat[si];
            if (!wp[k].vis) continue;
            float w = (float)WIN_W[k], h = (float)WIN_H[k];
            for (int pass = 0; pass < 2; pass++) {
                int hit = ((wp[k].x < bx1 && wp[k].x + w > bx0 && wp[k].y < by1 && wp[k].y + h > by0) || (wp[k].x < cx1 && wp[k].x + w > cx0 && wp[k].y < cy1 && wp[k].y + h > cy0));
                if (!hit) break;
                for (int ci = 0; ci < 10; ci++) {
                    float nx = CAND[(ci + si * 3 + pass * 5) % 10][0], ny = CAND[(ci + si * 3 + pass * 5) % 10][1];
                    int h2 = ((nx < bx1 && nx + w > bx0 && ny < by1 && ny + h > by0) || (nx < cx1 && nx + w > cx0 && ny < cy1 && ny + h > cy0));
                    if (h2) continue;
                    /* also avoid covering already placed higher-priority satellites' centers */
                    int over_other = 0;
                    for (int sj = 0; sj < si; sj++) {
                        int kj = sat[sj];
                        if (wp[kj].vis && nx < wp[kj].x + WIN_W[kj] - 40 && nx + w > wp[kj].x + 40 && ny < wp[kj].y + WIN_H[kj] - 40 && ny + h > wp[kj].y + 40) over_other = 1;
                    }
                    if (!over_other || pass == 1) {
                        wp[k].x = nx; wp[k].y = ny; break;
                    }
                }
                break;
            }
        }
    }

    /* Chapter / hook pop-up modal on top */
    int ce = chap_event(t);
    if (ce > 0 && sec != 9) {
        wp[W_CHAP].vis = 1;
        wp[W_CHAP].x = 580.0f + sinf(t * 5.0f) * 6.0f;
        wp[W_CHAP].y = 190.0f + cosf(t * 4.3f) * 5.0f;
        wp[W_CHAP].sub = ce;
    }
    /* Lyric dock pinned bottom, visible only on lyric lines */
    int li = active_lyric(t);
    wp[W_LYRIC].vis = (li >= 0 && t < SONG_DUR - 2.0f) ? 1 : 0;
    wp[W_LYRIC].x = 320.0f; wp[W_LYRIC].y = 944.0f;

    if (sec == 9) {
        /* Finale end plate: Stage center alone + clean end */
        float fade = out_cubic(clamp01((t - 222.705f) / 1.2f));
        wp[W_STAGE].vis = 1;
        wp[W_STAGE].x = lerpf(wp[W_STAGE].x, 384.0f, fade); wp[W_STAGE].y = lerpf(wp[W_STAGE].y, 132.0f, fade);
        wp[W_PRISM].vis = (t < 224.0f); wp[W_WAVE].vis = (t < 223.4f); wp[W_PLATE].vis = (t < 224.8f);
        wp[W_CHAP].vis = 0; wp[W_LYRIC].vis = 0;
    }
}

static int s_cw_virt = 1920, s_ch_virt = 1080;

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
        if (x != s_prev_x[i] || y != s_prev_y[i]) {
            fxtk_win_move(s_win_id[i], x, y);
            s_prev_x[i] = x; s_prev_y[i] = y;
        }
    }
    int ord2[NW] = { 0, 1, 2, 3, 4, 5 };
    int rank[NW];
    rank[W_STAGE] = 10; rank[W_PRISM] = 20; rank[W_WAVE] = 24; rank[W_PLATE] = 28;
    rank[W_LYRIC] = 46; rank[W_CHAP] = 52;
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
    s_alert_vis = wp[W_CHAP].vis;
}

/* ================= Visual helpers ================= */
static void draw_spec_bar(float x, float y, float w, float h) {
    for (int i = 0; i < 16; i++) srect(x + w * i / 16.0f, y, w / 16.0f + 1.0f, h, SPEC[i]);
}
static void draw_star_ring(float cx, float cy, float r0, float r1, int n, float rot, uint32_t col) {
    for (int i = 0; i < n; i++) {
        float a = rot + i * 6.2831853f / n;
        star4(cx + cosf(a) * r0, cy + sinf(a) * r0, r1, col);
    }
}

/* Semantic visual scenes tied 1:1 to Chinese lyric meaning (legible without knowing Japanese) */
enum { LM_AWAKEN = 0, LM_BLINK, LM_RAINBOW, LM_RIBBON, LM_NEVERFADE, LM_SHINE, LM_DREAM, LM_HEART, LM_TIME, LM_UNBROKEN, LM_GATHER, LM_HOOK };

static void heart_fill(float cx, float cy, float size, uint32_t col) {
    const int N = 36;
    float prevx = cx, prevy = cy;
    for (int i = 0; i <= N; i++) {
        float a = i * 6.2831853f / N;
        float hx = 16.0f * powf(sinf(a), 3);
        float hy = -(13.0f * cosf(a) - 5.0f * cosf(2 * a) - 2.0f * cosf(3 * a) - cosf(4 * a));
        float px = cx + hx * size / 16.0f, py = cy + hy * size / 16.0f;
        if (i > 0) triw(cx, cy, prevx, prevy, px, py, col);
        prevx = px; prevy = py;
    }
}
static void crescent_draw(float cx, float cy, float r, uint32_t col, uint32_t bg) {
    circw(cx, cy, r, col);
    circw(cx + r * 0.42f, cy - r * 0.18f, r * 0.88f, bg);
}
static void cloud_draw(float cx, float cy, float r, uint32_t col) {
    circw(cx - r * 0.7f, cy + r * 0.15f, r * 0.62f, col);
    circw(cx + r * 0.65f, cy + r * 0.18f, r * 0.58f, col);
    circw(cx - r * 0.15f, cy - r * 0.2f, r * 0.8f, col);
    circw(cx + r * 0.2f, cy - r * 0.05f, r * 0.68f, col);
    srect(cx - r * 1.2f, cy + r * 0.1f, r * 2.4f, r * 0.65f, col);
}
static void ribbon_band(float cx, float cy, float span, float t, float phase, float amp, uint32_t col, uint32_t hi) {
    const int N = 40;
    float prevx = 0, prevy = 0;
    for (int i = 0; i <= N; i++) {
        float u = i / (float)N - 0.5f;
        float x = cx + u * span;
        float y = cy + sinf(u * 9.0f + t * 2.4f + phase) * amp + cosf(u * 5.0f - t * 1.6f + phase) * amp * 0.45f;
        if (i > 0) {
            linew(prevx, prevy, x, y, 34.0f, col);
            linew(prevx, prevy - 8.0f, x, y - 8.0f, 4.0f, hi);
        }
        prevx = x; prevy = y;
    }
}
static void firework(float cx, float cy, float t, float period, float offset, uint32_t col) {
    float ph = fmodf(t + offset, period) / period;
    float r = 40.0f + out_cubic(ph) * 260.0f;
    int fade_k = (int)((1.0f - ph) * 255.0f);
    uint32_t c = mixc(C_NIGHT, col, fade_k / 255.0f);
    for (int k = 0; k < 16; k++) {
        float a = k * 6.2831853f / 16.0f + offset;
        float x1 = cx + cosf(a) * r * 0.45f, y1 = cy + sinf(a) * r * 0.45f;
        float x2 = cx + cosf(a) * r, y2 = cy + sinf(a) * r;
        linew(x1, y1, x2, y2, 4.0f, c);
        if (ph < 0.7f) star4(x2, y2, 9.0f * (1.0f - ph), C_GOLD_HI);
    }
}

static int lyric_motif(int li) {
    if (li < 0 || li >= N_LYR) return LM_RAINBOW;
    const char *s = LYR[li].text;
    if (strstr(s, "色鮮") || strstr(s, "色鲜")) return LM_RAINBOW;
    if (strstr(s, "重なり") || strstr(s, "メロディ")) return LM_RIBBON;
    if (strstr(s, "色褪")) return LM_NEVERFADE;
    if (strstr(s, "輝") || strstr(s, "辉") || strstr(s, "美しい")) return LM_SHINE;
    if (strstr(s, "夢") || strstr(s, "梦")) return LM_DREAM;
    if (strstr(s, "心の中") || strstr(s, "在り続")) return LM_HEART;
    if (strstr(s, "時間") || strstr(s, "时间")) return LM_TIME;
    if (strstr(s, "変わらない")) return LM_UNBROKEN;
    if (strstr(s, "僕らは") || strstr(s, "仆ら")) return LM_GATHER;
    if (strstr(s, "Dream")) return LM_HOOK;
    if (strstr(s, "瞬く")) return LM_BLINK;
    return LM_AWAKEN;
}

static void draw_scene_by_id(int m, float t, int bright, uint32_t bg) {
    float cx = 960.0f, cy = 450.0f;
    uint32_t ink = bright ? C_INK : C_TEXT;
    if (m == LM_RAINBOW) {
        /* Prism refraction fan */
        float R = 250.0f, px = cx - 180.0f, py = cy + 10.0f;
        float ang = sinf(t * 0.5f) * 0.08f;
        float v0x = px + cosf(-1.5708f + ang) * R, v0y = py + sinf(-1.5708f + ang) * R;
        float v1x = px + cosf(0.5236f + ang) * R, v1y = py + sinf(0.5236f + ang) * R;
        float v2x = px + cosf(2.618f + ang) * R, v2y = py + sinf(2.618f + ang) * R;
        linew(40, py + 20, px - 30, py + 6, 16, mixc(bg, C_TEXT, 0.4f));
        linew(40, py + 20, px - 30, py + 6, 5, ink);
        float ex = px + 110.0f, ey = py + 20.0f;
        linew(v0x, v0y, v1x, v1y, 6, ink); linew(v1x, v1y, v2x, v2y, 6, ink); linew(v2x, v2y, v0x, v0y, 6, ink);
        linew(px - 20, py - 60, ex, ey, 4, mixc(bg, C_CYAN, 0.6f));
        float spread = 0.50f + 0.14f * env_val(ENV_LOW, t);
        for (int i = 0; i < 24; i++) {
            float u = i / 23.0f;
            float a = (0.36f - u * spread) + sinf(t * 0.7f) * 0.05f;
            uint32_t cc = SPEC[i % 16];
            linew(ex, ey, ex + cosf(a) * 1100, ey + sinf(a) * 1100, 22, mixc(bg, cc, 0.24f));
            linew(ex, ey, ex + cosf(a) * 1100, ey + sinf(a) * 1100, 8, cc);
        }
        draw_star_ring(960, 450, 760, 20, 8, t * 0.3f, C_GOLD_HI);
    } else if (m == LM_RIBBON) {
        /* Intertwined ribbons: official cover ribbon motif for interwoven melodies */
        ribbon_band(cx, cy - 40, 1680, t, 0.0f, 140.0f, C_PINK, C_PINK_HI);
        ribbon_band(cx, cy - 20, 1680, t, 3.14f, 140.0f, C_CYAN_D, C_CYAN_HI);
        ribbon_band(cx, cy, 1680, t, 0.6f, 130.0f, C_PINK, C_PINK_HI);
        ribbon_band(cx, cy + 20, 1680, t, 3.74f, 130.0f, C_CYAN_D, C_CYAN_HI);
        ringw(cx, cy, 110 + 14 * kick_pulse(t), 8, C_GOLD, 36);
        star4(cx, cy, 58, C_GOLD_HI);
        draw_star_ring(cx, cy, 520, 18, 6, -t * 0.3f, C_GOLD);
    } else if (m == LM_NEVERFADE) {
        /* Monochrome grey world outside, vivid un-fading rainbow rings inside core */
        for (int i = 0; i < 7; i++) {
            ringw(cx - 20, cy, 640 - i * 78, 44, SPEC[i * 2], 36);
        }
        /* grey rain-like bars around edges that cannot touch inner rainbow core */
        for (int i = 0; i < 36; i++) {
            float a = i * 6.2831853f / 36.0f + t * 0.1f;
            float r1 = 700, r2 = 980;
            uint32_t gc = (i % 2) ? C_MUTE : C_SUB;
            linew(cx + cosf(a) * r1, cy + sinf(a) * r1 * 0.78f, cx + cosf(a) * r2, cy + sinf(a) * r2 * 0.78f, 12, mixc(bg, gc, 0.65f));
        }
        ringw(cx - 20, cy, 205, 12, C_GOLD_HI, 36);
        star4(cx - 20, cy, 95 + 8 * kick_pulse(t), C_GOLD_HI);
    } else if (m == LM_SHINE) {
        /* Golden radiant starburst */
        float base_a = t * 0.18f;
        for (int i = 0; i < 36; i++) {
            float a = base_a + i * 6.2831853f / 36.0f;
            float r2 = 760.0f + 120.0f * sinf(t * 2.0f + i * 1.7f);
            uint32_t rc = (i % 2) ? C_GOLD : C_CYAN_HI;
            linew(cx + cosf(a) * 150, cy + sinf(a) * 150, cx + cosf(a) * r2, cy + sinf(a) * r2 * 0.85f, (i % 3 == 0) ? 14 : 7, mixc(bg, rc, 0.7f));
        }
        circw(cx, cy, 135 + 16 * kick_pulse(t), C_GOLD);
        circw(cx, cy, 105, C_GOLD_HI);
        star4(cx, cy, 95, C_TEXT);
        draw_star_ring(cx, cy, 380, 24, 10, t * 0.35f, C_GOLD_HI);
        draw_star_ring(cx, cy, 600, 18, 14, -t * 0.25f, C_PINK_HI);
    } else if (m == LM_DREAM) {
        /* Crescent moon + pastel clouds + dream bubbles + stars */
        uint32_t sky_bg = bright ? C_MILK : C_NIGHT;
        ringw(650, 360, 290, 5, mixc(sky_bg, C_GOLD, 0.5f), 40);
        crescent_draw(640, 350, 175, C_GOLD_HI, sky_bg);
        star4(820, 240, 26, C_GOLD); star4(540, 180, 18, C_CYAN_HI); star4(900, 340, 20, C_PINK_HI);
        cloud_draw(780, 610, 120, mixc(sky_bg, C_PINK, 0.38f));
        cloud_draw(1140, 560, 105, mixc(sky_bg, C_CYAN, 0.32f));
        cloud_draw(1330, 640, 90, mixc(sky_bg, C_VIOLET, 0.35f));
        for (int i = 0; i < 7; i++) {
            float bx = 520.0f + i * 160.0f + sinf(t * 0.6f + i) * 24;
            float by = 380.0f - ((t * 35.0f + i * 73.0f) - floorf((t * 35.0f + i * 73.0f) / 340.0f) * 340.0f);
            ringw(bx, by, 20 + (i % 3) * 8, 3.5f, C_PINK_HI, 16);
        }
    } else if (m == LM_HEART) {
        /* Heartbeat core pulsing on the kick drum */
        float kp = kick_pulse(t);
        for (int r = 6; r >= 1; r--) ringw(cx, cy - 20, 120 + r * 58 + kp * 12, 20, mixc(bg, C_PINK, 0.10f + 0.05f * r), 36);
        heart_fill(cx, cy - 20, 290.0f + 38.0f * kp, C_PINK_D);
        heart_fill(cx, cy - 30, 235.0f + 32.0f * kp, C_PINK);
        heart_fill(cx - 26, cy - 70, 120.0f + 10.0f * kp, C_PINK_HI);
        draw_star_ring(cx, cy - 20, 420, 16, 12, t * 0.4f, C_GOLD);
    } else if (m == LM_TIME) {
        /* Clock dial: lyrics about time flowing */
        ringw(cx, cy, 280, 12, C_GOLD, 40);
        ringw(cx, cy, 300, 3, C_CYAN, 40);
        for (int i = 0; i < 12; i++) {
            float a = i * 6.2831853f / 12.0f - 1.5708f;
            linew(cx + cosf(a) * 242, cy + sinf(a) * 242, cx + cosf(a) * 266, cy + sinf(a) * 266, (i % 3 == 0) ? 8 : 4, C_GOLD_HI);
        }
        float ah = t * 0.35f - 1.2f, am = t * 1.9f;
        linew(cx, cy, cx + cosf(ah) * 145, cy + sinf(ah) * 145, 14, C_TEXT);
        linew(cx, cy, cx + cosf(am) * 220, cy + sinf(am) * 220, 8, C_CYAN_HI);
        circw(cx, cy, 18, C_PINK);
        ringw(cx, cy, 420 + 10 * sinf(t), 3, C_VIOLET, 48);
        ringw(cx, cy, 540, 2, mixc(bg, C_CYAN, 0.4f), 48);
    } else if (m == LM_UNBROKEN) {
        /* Two interlocking rings: unchanging */
        ringw(cx - 120, cy, 185, 26, C_CYAN, 40);
        ringw(cx + 120, cy, 185, 26, C_GOLD, 40);
        ring_seg(cx - 120, cy, 185, 26, -0.55f, 0.55f, C_CYAN, 10);
        ring_seg(cx + 120, cy, 185, 26, 2.59f, 3.69f, C_GOLD, 10);
        ringw(cx - 120, cy, 205, 3, C_CYAN_HI, 40);
        ringw(cx + 120, cy, 205, 3, C_GOLD_HI, 40);
        draw_star_ring(cx, cy, 420, 16, 8, t * 0.3f, C_PINK);
    } else if (m == LM_GATHER) {
        /* Scattered lights gathering into one constellation ring */
        float prog = 0.5f + 0.5f * sinf(t * 1.4f);
        for (int i = 0; i < 12; i++) {
            float a = i * 6.2831853f / 12.0f;
            float r = lerpf(780.0f, 250.0f, 0.4f + 0.6f * prog);
            float px = cx + cosf(a + t * 0.2f) * r, py = cy + sinf(a + t * 0.2f) * r * 0.72f;
            float px2 = cx + cosf(a + 6.2831853f / 12.0f + t * 0.2f) * r, py2 = cy + sinf(a + 6.2831853f / 12.0f + t * 0.2f) * r * 0.72f;
            linew(px, py, px2, py2, 3, mixc(bg, C_CYAN, 0.6f));
            circw(px, py, 18, SPEC[i]);
        }
        ringw(cx, cy, 250, 4, C_GOLD, 36);
        star4(cx, cy, 65 + 10 * kick_pulse(t), C_GOLD_HI);
    } else if (m == LM_HOOK) {
        /* Dream Away fireworks + prism rainbow burst */
        firework(480, 380, t, 1.3333f, 0.0f, C_PINK);
        firework(1420, 360, t, 1.3333f, 0.45f, C_CYAN);
        firework(960, 300, t, 1.3333f, 0.88f, C_GOLD);
        for (int i = 0; i < 20; i++) {
            float a = (i - 9.5f) * 0.065f;
            linew(960, 620, 960 + sinf(a) * 1100, 620 - cosf(a) * 900, 10, mixc(bg, SPEC[i % 16], 0.55f));
        }
        ringw(960, 610, 120 + 16 * kick_pulse(t), 5, C_GOLD_HI, 32);
    } else {
        /* LM_AWAKEN: gentle awakening sunrise halo */
        for (int i = 0; i < 8; i++) ringw(cx, cy + 40, 120 + i * 64, 20, mixc(bg, i % 2 ? C_GOLD : C_PINK, 0.28f + i * 0.05f), 36);
        circw(cx, cy + 40, 95, C_GOLD_HI);
        for (int i = 0; i < 24; i++) {
            float a = i * 6.2831853f / 24 + t * 0.15f;
            linew(cx + cosf(a) * 620, cy + 40 + sinf(a) * 480, cx + cosf(a) * 860, cy + 40 + sinf(a) * 680, 4, C_CYAN);
        }
    }
}

static void draw_spec_bar_local(float x, float y, float w, float h) {
    for (int i = 0; i < 16; i++) srect(x + w * i / 16.0f, y, w / 16.0f + 1.0f, h, SPEC[i]);
}

static void stage_typography_new(float t, int sec, int bright, uint32_t bg) {
    if (chap_event(t) > 0) return; /* modal card owns the hero moment */
    int li = active_lyric(t);
    int vocal_zone = (sec == 1 || sec == 2 || sec == 5 || sec == 7);
    if (li >= 0 && vocal_zone) {
        const LyrLine *l = &LYR[li];
        float u = clamp01((t - l->t) / l->dur);
        srect(210, 766, 1500, 188, bg);
        draw_spec_bar_local(210, 766, 1500, 4);
        uint32_t dim = bright ? mixc(C_MILK, C_INK, 0.35f) : mixc(bg, C_TEXT, 0.38f);
        uint32_t brc = bright ? C_INK : (sec == 2 || sec == 7 ? C_GOLD_HI : C_CYAN_HI);
        /* Big Chinese meaning front & center; Japanese original small below */
        txt_karaoke(l->zh, 960, 828, 68, dim, brc, 1, u);
        txt(l->text, 960, 912, 24, bright ? C_INK_SUB : C_SUB, 1);
    } else if (sec == 3 || sec == 6 || sec == 7) {
        int beat_idx = (int)floorf((t - BEAT_ORIGIN) / BEAT_SEC);
        static const int WORDS[] = { PL_TITLE, PL_C_SHINE, PL_C_NEVER, PL_C_RAINBOW, PL_C_IRID, PL_C_DISP, PL_C_SUPER, PL_C_REFR };
        int wid = WORDS[(beat_idx * 5 + beat_idx / 4) % (int)(sizeof(WORDS)/sizeof(WORDS[0]))];
        float ph = ((t - BEAT_ORIGIN) / BEAT_SEC); ph -= floorf(ph);
        float pop = 0.85f + 0.15f * out_cubic(clamp01(ph / 0.16f));
        srect(420, 850, 1080, 158, C_NIGHT);
        draw_spec_bar_local(420, 850, 1080, 3);
        placard_draw_box(wid, 960, 930, 100.0f * pop, 940.0f, 1.0f);
    } else if (sec == 0) {
        placard_draw_box(PL_TITLE, 960, 840, 120.0f, 1100.0f, clamp01((t - 0.5f) / 0.7f));
        txt("DJ Noriken & DJ Genki feat. Yukacco", 960, 942, 34, C_SUB, 1);
    }
}

static void render_stage(float t) {
    int sec = section_id(t);
    int bright = 0;
    if ((sec == 3 || sec == 6) && fmodf(floorf((t - BEAT_ORIGIN) / (2 * BEAT_SEC)), 16.0f) < 1.0f) bright = 1;

    int li = active_lyric(t);
    int vocal_zone = (sec == 1 || sec == 2 || sec == 5 || sec == 7);
    int m;
    if (li >= 0 && vocal_zone) {
        m = lyric_motif(li);
    } else {
        /* Instrumental sections: cycle meaningful dream/prism motifs on musical grid */
        static const int DROP_M[5] = { LM_RAINBOW, LM_HOOK, LM_SHINE, LM_RIBBON, LM_NEVERFADE };
        float period = (sec == 3 || sec == 6 || sec == 7) ? (4 * BEAT_SEC) : (8 * BEAT_SEC);
        int g = (int)floorf((t - BEAT_ORIGIN) / period); if (g < 0) g = 0;
        if (sec == 9) m = LM_HOOK; else if (sec == 4) m = LM_DREAM; else m = DROP_M[g % 5];
    }

    uint32_t bg = bright ? C_MILK : ((m == LM_DREAM || sec == 4) ? C_VOID : C_NIGHT);
    srect(0, 0, 1920, 1080, bg);
    draw_scene_by_id(m, t, bright, bg);

    draw_spec_bar_local(80, 50, 360, 5);
    txt(section_code(sec), 80, 90, 24, bright ? C_INK_SUB : C_SUB, 0);
    /* Show Chinese section tag too for zero-Japanese clarity */
    static const char *SEC_CN[10] = { "前奏 · 白光", "主歌 · 追寻", "推进 · 汇聚", "爆发 · 七彩", "间奏 · 梦境", "副歌 · 闪耀", "爆发 · 交织", "终章 · 虹彩", "尾声 · 余光", "终幕 · 梦行" };
    txt(SEC_CN[sec % 10], 1840, 90, 34, bright ? C_INK : C_CYAN_HI, 2);
    stage_typography_new(t, sec, bright, bg);
}

static void render_prism(float t) {
    /* virtual 1280x800 */
    srect(0, 0, 1280, 800, C_NIGHT);
    for (int gx = 0; gx < 1280; gx += 64) linew(gx, 0, gx, 800, 1, C_NIGHT2);
    for (int gy = 0; gy < 800; gy += 64) linew(0, gy, 1280, gy, 1, C_NIGHT2);
    rframe(12, 12, 1256, 776, 3, C_MUTE);
    draw_spec_bar_local(28, 28, 220, 5);
    txt("白光进入棱镜 -> 分出七彩", 260, 34, 24, C_CYAN_HI, 0);

    float cx = 330, cy = 400, R = 170;
    float v0x = cx, v0y = cy - R, v1x = cx - R * 0.86f, v1y = cy + R * 0.5f, v2x = cx + R * 0.86f, v2y = cy + R * 0.5f;
    linew(v0x, v0y, v1x, v1y, 5, C_CYAN_HI); linew(v1x, v1y, v2x, v2y, 5, C_CYAN_HI); linew(v2x, v2y, v0x, v0y, 5, C_CYAN_HI);
    float ex = cx + 90, ey = cy + 18;
    linew(30, ey - 20, ex - 40, ey, 8, C_TEXT);
    float spread = 0.52f + 0.16f * env_val(ENV_LOW, t);
    for (int i = 0; i < 16; i++) {
        float u = i / 15.0f;
        float a = (0.22f - u * spread) + sinf(t * 0.9f) * 0.04f;
        float x2 = ex + cosf(a) * 900, y2 = ey + sinf(a) * 900;
        linew(ex, ey, x2, y2, 18, mixc(C_NIGHT, SPEC[i], 0.24f));
        linew(ex, ey, x2, y2, 7, SPEC[i]);
    }
    draw_spec_bar_local(40, 706, 780, 10);
    const char *lbl[3] = { "低音", "中音", "高音" };
    const unsigned char *ar[3] = { ENV_LOW, ENV_MID, ENV_HIGH };
    for (int k = 0; k < 3; k++) {
        float v = clamp01(env_val(ar[k], t) * 0.75f);
        srect(880, 620 - k * 55, 340, 26, C_NIGHT2);
        srect(880, 620 - k * 55, 340 * v, 26, SPEC[k * 5]);
        txt(lbl[k], 868, 620 - k * 55 + 12, 24, C_SUB, 2);
    }
}

static void render_wave(float t) {
    int sec = section_id(t);
    srect(0, 0, 960, 600, C_NIGHT);
    rframe(10, 10, 940, 580, 3, C_MUTE);
    draw_spec_bar_local(24, 24, 160, 4);
    static const char *SEC_SHORT[10] = { "前奏", "主歌", "推进", "爆发", "间奏", "副歌", "爆发", "终章", "尾声", "终幕" };
    txt(SEC_SHORT[sec % 10], 210, 30, 34, C_CYAN, 0);
    txt("180 BPM", 936, 28, 24, C_PINK_HI, 2);

    float cx = 480, cy = 280;
    float kp = kick_pulse(t);
    ringw(cx, cy, 114 + 8 * kp, 5, C_CYAN, 36);
    for (int i = 0; i < 48; i++) {
        float a = i * 6.2831853f / 48.0f - 1.5708f + t * 0.15f;
        float v = env_val(ENV_B16[i % 16], t);
        float r1 = 126, r2 = r1 + 20 + v * 125 + kp * 22;
        linew(cx + cosf(a) * r1, cy + sinf(a) * r1, cx + cosf(a) * r2, cy + sinf(a) * r2, 10, SPEC[i % 16]);
    }
    txt("180", cx, cy - 10, 100, C_TEXT, 1);
    txt("拍/分", cx, cy + 62, 24, C_SUB, 1);
    float px = 40, pw = 880, py = 548;
    srect(px, py, pw, 8, C_NIGHT2);
    float u = clamp01(t / SONG_DUR);
    srect(px, py, pw * u, 8, C_CYAN);
    static const float marks[9] = { 13.872f, 35.2f, 56.455f, 100.7f, 120.705f, 141.788f, 182.7f, 205.7f, 222.7f };
    for (int i = 0; i < 9; i++) srect(px + pw * marks[i] / SONG_DUR, py - 5, 3, 18, C_PINK);
    char ts[32]; snprintf(ts, sizeof ts, "%d / %d 秒", (int)t, (int)SONG_DUR);
    txt(ts, 480, 508, 24, C_SUB, 1);
}

static void render_plate(float t) {
    /* Cover art + ribbons + rainbow rings + Chinese lyric cards — zero formula plates */
    int sec = section_id(t);
    float period = (sec == 3 || sec == 6 || sec == 7) ? (4 * BEAT_SEC) : (8 * BEAT_SEC);
    int idx = (int)floorf((t - BEAT_ORIGIN) / period); if (idx < 0) idx = 0;
    int mode = idx % 5; /* 0,4 cover art (2/5 of time), 1 ribbons, 2 rainbow halo, 3 Chinese card */

    if (mode == 0 || mode == 4) {
        srect(0, 0, 1280, 800, C_NIGHT);
        float s = 540.0f, cx = 640.0f, cy = 370.0f + sinf(t * 1.2f) * 8.0f;
        srect(cx - s / 2 + 20, cy - s / 2 - 16, s, s, C_PINK);
        srect(cx - s / 2 - 20, cy - s / 2 + 16, s, s, C_CYAN);
        if (s_album) fx_draw_image(s_album, (int)lroundf((cx - s / 2) * s_kx), (int)lroundf((cy - s / 2) * s_ky), (int)lroundf(s * s_kx), (int)lroundf(s * s_ky));
        rframe(cx - s / 2, cy - s / 2, s, s, 4, C_TEXT);
        ribbon_band(640, 715, 900, t, 0.0f, 22.0f, C_PINK, C_PINK_HI);
        txt("Dream Away", 640, 738, 44, C_CYAN_HI, 1);
        draw_star_ring(190, 380, 130, 16, 5, t * 0.4f, C_GOLD);
        draw_star_ring(1090, 380, 130, 16, 5, -t * 0.4f, C_PINK);
        return;
    }
    srect(0, 0, 1280, 800, C_VOID);
    rframe(18, 18, 1244, 764, 3, C_MUTE);
    if (mode == 1) {
        ribbon_band(640, 380, 1050, t, 0.0f, 110.0f, C_PINK, C_PINK_HI);
        ribbon_band(640, 400, 1050, t, 3.14f, 110.0f, C_CYAN_D, C_CYAN_HI);
        ribbon_band(640, 420, 1050, t, 1.57f, 100.0f, C_PINK, C_GOLD_HI);
        txt("交织的旋律", 640, 715, 48, C_CYAN_HI, 1);
    } else if (mode == 2) {
        for (int i = 0; i < 12; i++) ringw(640, 360, 380 - i * 28, 24, SPEC[i], 32);
        star4(640, 360, 85 + 10 * kick_pulse(t), C_GOLD_HI);
        txt("彩虹光轮", 640, 720, 48, C_GOLD_HI, 1);
    } else {
        int li = active_lyric(t);
        ribbon_band(640, 200, 900, t, 0.0f, 18.0f, C_PINK, C_PINK_HI);
        if (li >= 0) {
            float u = clamp01((t - LYR[li].t) / LYR[li].dur);
            txt_karaoke(LYR[li].zh, 640, 430, 68, mixc(C_VOID, C_TEXT, 0.4f), C_GOLD_HI, 1, u);
            txt(LYR[li].text, 640, 560, 34, C_SUB, 1);
        } else {
            placard_draw_box(PL_C_SHINE, 640, 420, 90.0f, 760.0f, 1.0f);
        }
        txt("歌词速览", 640, 720, 34, C_CYAN, 1);
    }
}


static void render_chap(float t, int ev) {
    /* virtual 1520x840 — clean chapter modal, Chinese main word */
    srect(0, 0, 1520, 840, C_NIGHT);
    srect(0, 0, 1520, 14, C_PINK); srect(0, 826, 1520, 14, C_CYAN);
    rframe(22, 22, 1476, 796, 3, C_CYAN_HI);
    draw_spec_bar_local(46, 52, 1428, 8);
    txt("Dream Away · 章节", 50, 100, 34, C_SUB, 0);
    txt("180 BPM", 1470, 100, 34, C_PINK_HI, 2);

    float since = 0.0f;
    if (ev == 1) since = t - 12.705f; else if (ev == 2) since = t - 102.372f; else if (ev == 3) since = t - 182.705f;
    else if (ev == 4) since = t - 56.372f; else if (ev == 5) since = t - 141.705f; else if (ev == 6) since = t - 205.372f;
    float kIn = out_cubic(clamp01(since / 0.2f));

    if (ev >= 4) {
        ringw(760, 410, 320, 6, C_PINK, 36);
        ringw(760, 410, 370, 3, C_CYAN, 36);
        draw_star_ring(760, 410, 420, 20, 10, t * 0.5f, C_GOLD);
        placard_draw_box(PL_TITLE, 760, 375, 180.0f * (0.85f + 0.15f * kIn), 980.0f, clamp01(since / 0.12f));
        placard_draw_box(PL_C_DREAM, 760, 610, 76.0f, 640.0f, 1.0f);
    } else {
        const char *rom = ev == 1 ? "I" : (ev == 2 ? "II" : "III");
        int cn_pl = ev == 1 ? PL_C_DISP : (ev == 2 ? PL_C_SUPER : PL_C_IRID);
        const char *en_s = ev == 1 ? "DISPERSION" : (ev == 2 ? "SUPERPOSITION" : "IRIDESCENCE");
        txt(rom, 270, 420, 144, C_CYAN_HI, 1);
        linew(470, 210, 470, 650, 3, C_MUTE);
        placard_draw_box(cn_pl, 980, 370, 150.0f * (0.8f + 0.2f * kIn), 880.0f, clamp01(since / 0.16f));
        txt(en_s, 980, 560, 44, C_SUB, 1);
    }
}

static void render_lyric(float t) {
    int li = active_lyric(t);
    srect(0, 0, 1280, 124, C_NIGHT);
    draw_spec_bar_local(0, 0, 1280, 4);
    rframe(0, 0, 1280, 124, 2, C_MUTE);
    if (li < 0) return;
    const LyrLine *l = &LYR[li];
    float u = clamp01((t - l->t) / l->dur);
    char num[12]; snprintf(num, sizeof num, "%02d", li + 1);
    txt(num, 26, 62, 24, C_CYAN, 0);
    /* Top row Chinese bold bright karaoke, bottom row Japanese original */
    txt_karaoke(l->zh, 640, 46, 44, mixc(C_NIGHT, C_TEXT, 0.45f), C_GOLD_HI, 1, u);
    txt(l->text, 640, 102, 24, C_SUB, 1);
}

/* ================= Callbacks ================= */
static int s_cur_ev = 0;

static void cb_stage(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1920, 1080); stack_reset_clip(); render_stage(g_t); }
static void cb_prism(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1280, 800); stack_reset_clip(); render_prism(g_t); }
static void cb_wave(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 960, 600); stack_reset_clip(); render_wave(g_t); }
static void cb_plate(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1280, 800); stack_reset_clip(); render_plate(g_t); }
static void cb_chap(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1520, 840); stack_reset_clip(); if (s_alert_vis) render_chap(g_t, s_cur_ev); }
static void cb_lyric(fx_widget_t *w, void *ud) { (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch); setup_canvas(cw, ch, 1280, 124); stack_reset_clip(); render_lyric(g_t); }

static void render_visible_windows(float t, WinPos wp[NW]) {
    g_t = t;
    s_cur_ev = chap_event(t);
    for (int i = 0; i < NW; i++) {
        if (!wp[i].vis || s_win_id[i] < 0) continue;
        fxtk_win_begin(s_win_id[i]);
        fx_root_select(s_roots[i]);
        fx_repaint();
        fx_poll();
        fxtk_win_end(s_win_id[i]);
    }
}

#ifdef _WIN32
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
static int enum_cnt_topmost(HWND hwnd, LPARAM lp) {
    (void)lp;
    DWORD pid = 0; GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    char cls[64] = { 0 }; GetClassNameA(hwnd, cls, 63);
    if (strcmp(cls, "fxtk_mw") != 0) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex & WS_EX_TOPMOST) (*(int *)lp)++;
    return TRUE;
}
static void strip_topmost_all(void) { EnumWindows(enum_strip_topmost, 0); }
static int count_topmost_mw(void) { int n = 0; EnumWindows(enum_cnt_topmost, (LPARAM)&n); return n; }
#endif

static void destroy_all_windows(void) {
    for (int i = 0; i < NW; i++) {
        if (s_win_id[i] >= 0 && fxtk_win_alive(s_win_id[i])) fxtk_win_destroy(s_win_id[i]);
        s_win_id[i] = -1;
    }
    fxtk_win_poll();
}

static void (*const WIN_CBS[NW])(fx_widget_t *, void *) = { cb_stage, cb_prism, cb_wave, cb_plate, cb_chap, cb_lyric };

int main(int argc, char **argv) {
    (void)argc;
    setvbuf(stdout, NULL, _IONBF, 0);
    placards_init();
    load_album();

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
    if (getenv("DA_T0")) t0 = atof(getenv("DA_T0"));

    fxtk_mw_register();
    if (fxtk_win_init() != 0) { fprintf(stderr, "[da-mw] fxtk_win_init failed\n"); return 1; }
    for (int i = 0; i < NW; i++) s_win_id[i] = -1;

    for (int i = 0; i < NW; i++) {
        s_win_id[i] = fxtk_win_create_ex(WIN_W[i], WIN_H[i], 40 + i * 40, 40 + i * 30, WIN_TITLE[i], FXTK_WIN_BORDERLESS);
        if (s_win_id[i] < 0) { fprintf(stderr, "[da-mw] create win %d failed\n", i); destroy_all_windows(); return 1; }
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
    WinPos wp0[NW];
    for (int i = 0; i < NW; i++) s_prev_x[i] = s_prev_y[i] = -99999, s_prev_vis[i] = -1;
    compute_winpos((float)t0, wp0);
    apply_win_states((float)t0, wp0);
    render_visible_windows((float)t0, wp0);

#ifndef _WIN32
    const char *stills_e = getenv("DA_STILL_TIMES");
    if (stills_e) {
        Display *cdpy = XOpenDisplay(NULL);
        Window rootw = cdpy ? RootWindow(cdpy, DefaultScreen(cdpy)) : 0;
        if (cdpy) { XSetWindowBackground(cdpy, rootw, 0x00050913UL); XClearWindow(cdpy, rootw); XSync(cdpy, False); }
        const char *dirb = getenv("DA_STILL_DIR") ? getenv("DA_STILL_DIR") : "/tmp";
        char buf[1024]; snprintf(buf, sizeof(buf), "%s", stills_e);
        unsigned char *rgb = (unsigned char *)malloc((size_t)1920 * 1080 * 3);
        int idx = 0; char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            float t = (float)atof(tok);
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
    find_asset("assets/audio/audio.wav", "audio.wav", s_audio_path, sizeof s_audio_path);
    if (s_want_audio) start_ffplay_at(t0);
#endif

    double last_t = fxtk_win_time();
    int lk = -1, prev_b3 = 0, frame_cnt = 0;
    while (!fxtk_win_quit() && !s_stop_flag) {
        fxtk_win_poll();
        double now = fxtk_win_time();
        double dt = now - last_t; last_t = now;
        if (dt < 0 || dt > 0.1) dt = 0.0;
        if (!s_paused) s_t_cur += dt;
        double t_cur = s_t_cur;

        if (t_cur >= SONG_DUR - 0.05) { t_cur = 0.0; s_t_cur = 0.0; if (s_want_audio) audio_play_or_restart(0.0); }
        if (s_want_audio && !s_paused) {
#ifdef _WIN32
            double p = audio_pos_sec();
            if (p > 0.01) { double e = p - t_cur; if (e > 0.07 || e < -0.07) { t_cur += e * 0.2; s_t_cur = t_cur; } }
#else
            int st = 0; pid_t r = waitpid(audio_pid, &st, WNOHANG);
            if (r > 0) { audio_pid = -1; audio_play_or_restart(t_cur); }
#endif
        }

        fx_keyev_t ev = fx_last_key();
        int ch0 = (int)ev.utf8[0];
        if (ev.down && ev.key != lk) {
            if (ev.key == 32 || ev.key == FX_KEY_RETURN) {
                s_paused = !s_paused;
                if (s_want_audio) audio_set_pause(s_paused);
            } else if (ev.key == FX_KEY_ESCAPE || ch0 == 'q' || ch0 == 'Q') {
                break;
            } else if (ev.key == FX_KEY_LEFT || ev.key == FX_KEY_RIGHT) {
                t_cur += (ev.key == FX_KEY_LEFT) ? -5.0 : 5.0;
                if (t_cur < 0) t_cur = 0; if (t_cur > SONG_DUR - 1) t_cur = (double)(SONG_DUR - 1);
                s_t_cur = t_cur;
                if (s_want_audio) audio_play_or_restart(t_cur);
            } else if (ch0 >= '1' && ch0 <= '6') {
                static const float chap[6] = { 0.0f, 13.872f, 35.205f, 56.372f, 120.705f, 184.038f };
                t_cur = chap[ch0 - '1']; s_t_cur = t_cur;
                if (s_want_audio) audio_play_or_restart(t_cur);
            }
        }
        if (ev.down) lk = ev.key; else lk = -1;

#ifdef _WIN32
        if ((++frame_cnt % 30) == 0) strip_topmost_all();
        if (s_want_audio && !s_paused && t_cur >= 2.5 && t_cur < 4.5 && getenv("DA_DEBUG")) {
            static int logged_once = 0;
            if (!logged_once) { logged_once = 1; fprintf(stderr, "[dbg-win] MCI pos=%.3f topmost_left=%d\n", audio_pos_sec(), count_topmost_mw()); }
        }
        {
            POINT pt; GetCursorPos(&pt);
            int over_us = 0;
            for (int i = 0; i < NW; i++) {
                if (s_prev_vis[i] != 1) continue;
                if (pt.x >= s_prev_x[i] && pt.x <= s_prev_x[i] + WIN_W[i] && pt.y >= s_prev_y[i] && pt.y <= s_prev_y[i] + WIN_H[i]) over_us = 1;
            }
            int b3 = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) ? 1 : 0;
            if (b3 && !prev_b3 && over_us) break;
            prev_b3 = b3;
        }
#else
        if (qdpy && qroot) {
            Window rr = 0, child = 0;
            int rx = 0, ry = 0, wx = 0, wy = 0;
            unsigned int mask = 0;
            if (XQueryPointer(qdpy, qroot, &rr, &child, &rx, &ry, &wx, &wy, &mask)) {
                int over_us = 0;
                for (int i = 0; i < NW; i++) {
                    if (s_win_id[i] < 0 || !fxtk_win_alive(s_win_id[i])) continue;
                    if (rx >= s_prev_x[i] && rx <= s_prev_x[i] + WIN_W[i] && ry >= s_prev_y[i] && ry <= s_prev_y[i] + WIN_H[i] && s_prev_vis[i] == 1) over_us = 1;
                }
                int b3 = (mask & Button3Mask) ? 1 : 0;
                if (b3 && !prev_b3 && over_us) break;
                prev_b3 = b3;
            }
        }
#endif

        WinPos wp[NW];
        compute_winpos((float)t_cur, wp);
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
